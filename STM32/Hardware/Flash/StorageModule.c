#include "StorageModule.h"

#include "algorithm.h"
#include "string.h"
#include "use.h"
Flash_Event_t flash_event[4] = {0};
int flash_event_index = 0;
typedef enum {
  FLASH_GC_IDLE = 0,
  FLASH_GC_PREPARE,
  FLASH_GC_BLOCK_ERASE,
  FLASH_GC_WAIT_ERASE,
  FLASH_GC_COMPACT,
  FLASH_GC_ERASE_REST,
  FLASH_GC_DONE
} Flash_GC_State_t;

typedef struct {
  Flash_GC_State_t state;

  uint16_t valid_count;  // 有效结构体数量
  uint16_t index;        // 当前搬运的结构体编号
  uint16_t current_page; // 当前写入页或擦除页
  uint16_t copied_pages; // 当前结构体已搬运页数
} Flash_GC_Context_t;

static Flash_GC_Context_t flash_gc;
Flash_Map_t flash_map = {
    .log_cur = 0XFFFF, .config_cur = 0XFFFF, .config_addrs = {0}};
// 页大小
#define PAGE_SIZE 256
// 提取每页的实际有效数据负载长度，消除魔法数字
#define PAGE_PAYLOAD_SIZE (PAGE_SIZE - sizeof(Flash_Header_t))
#define SECTOR_PAGE_COUNT 16U
uint16_t begins[STORAGE_ID_MAX];
// 页缓冲区
static uint8_t Page_buf[PAGE_SIZE];
// 配置结构体映射地址
uint16_t copy_config_addrs[STORAGE_ID_MAX + 1];
// 配置结构体映射地址标志位
uint32_t config_version_map[STORAGE_ID_MAX + 1] = {0};
System_Error_t Flash_Write_PageRaw(Spi_Device *spi, uint32_t addr,
                                   const uint8_t *data, uint16_t len) {
  System_Error_t error = {.all = 0};
  if (len == 0 || len > PAGE_SIZE) {
    error.bits.module = MOD_FLASH;
    error.bits.errno = WDATA_LEN_LARGE;
    return error;
  }
  // 不允许跨页写
  if (((addr & (PAGE_SIZE - 1)) + len) > PAGE_SIZE) {
    error.bits.module = MOD_FLASH;
    error.bits.errno = WDATA_LEN_LARGE;
    return error;
  }
  Flash_Write_Enable(spi);
  Spi_Cs_Low(spi);
  Spi_RW(spi, WRITE_DATA);
  Flash_Write_Addr(spi, addr);
  for (uint16_t i = 0; i < len; i++) {
    Spi_RW(spi, data[i]);
  }
  Spi_Cs_Hight(spi);
  Flash_WaitBusy(spi);
  return error;
}
int Flash_GC_Start(void) {
  /* 当前已经在进行整理，不能重复启动 */
  if (flash_gc.state != FLASH_GC_IDLE && flash_gc.state != FLASH_GC_DONE) {
    return -1;
  }

  memset(&flash_gc, 0, sizeof(flash_gc));

  flash_gc.state = FLASH_GC_PREPARE;

  return 1;
}
// 从结构体的最后一页开始往前校验当前结构体每一页的CRC是否正确
System_Error_t Find_Last_Valid_Record(Spi_Device *spi, uint16_t id,
                                      uint32_t find_start_page,
                                      uint16_t *ret_start_index) {
  System_Error_t error = {.all = 0};

  uint16_t payload_per_page =
      PAGE_SIZE - sizeof(Flash_Header_t);      // 有效数据长度
  for (int i = find_start_page; i >= 0; i--) { // 从后往前找到符合的记录
    Flash_Header_t start_header;
    error = Flash_ReadData(spi, PAGE_TO_ADDR(i), (uint8_t *)&start_header,
                           sizeof(Flash_Header_t)); // 读取这一页的头信息
    if (start_header.magic == MAGIC_MASK &&
        start_header.id == id) { // 读取出来的是符合的记录头
      uint32_t total_pages =
          (start_header.len + payload_per_page - 1) / payload_per_page;
      uint32_t start_page = i - total_pages + 1; // 跳到开始页
      int j;

      Flash_ReadData(spi, PAGE_TO_ADDR(start_page), (uint8_t *)&start_header,
                     sizeof(Flash_Header_t)); // 读取这一页的头信息
      if (start_header.magic != MAGIC_MASK || start_header.id != id) {
        continue;
      }
      Flash_Header_t scan_header;
      for (j = i; j >= (int)start_page; j--) { // 从后往前校验每一页的CRC
        Flash_ReadData(spi, PAGE_TO_ADDR(j), (uint8_t *)&scan_header,
                       sizeof(Flash_Header_t)); // 读取这一页的头信息
        Flash_ReadData(spi, PAGE_TO_ADDR(j) + sizeof(Flash_Header_t), Page_buf,
                       payload_per_page); // 读取这一页的有效数据
        uint32_t offset = (j - start_page) * payload_per_page;
        uint32_t remain = scan_header.len - offset;
        uint16_t check_len =
            remain > payload_per_page ? payload_per_page : remain;
        uint16_t now_crc =
            CRC16_Calculate(Page_buf, check_len); // 计算有效部分的CRC
        if (now_crc != scan_header.crc16 ||
            scan_header.len != start_header.len ||
            scan_header.version != start_header.version ||
            scan_header.id != id) { // 如果校验失败退出
          break;
        }
      }
      if (j < (int)start_page) { // 如果不是中途退出说明校验成功
        *ret_start_index = start_page;
        return error;
      } else {
        error.bits.module = MOD_FLASH;
        error.bits.errno = FLASH_CRC_WAR;
      }
    }
  }
  error.bits.module = MOD_FLASH;
  error.bits.errno = FLASH_CRC_ERR;
  return error;
}
// 从结构体的第一页开始往后校验每一页的CRC是否正确
System_Error_t Verify_Record_From_Start(Spi_Device *spi, uint16_t id,
                                        uint16_t start_page,
                                        uint16_t *ret_end_page) {
  System_Error_t error = {.all = 0};
  Flash_Header_t cand_header;
  Flash_Header_t page_header;
  // 一页中有效数据的长度
  uint16_t payload_per_page = PAGE_SIZE - sizeof(Flash_Header_t);
  // 读取这一页的头信息
  error = Flash_ReadData(spi, PAGE_TO_ADDR(start_page), (uint8_t *)&cand_header,
                         sizeof(Flash_Header_t));
  if (error.all)
    return error;
  // 如果这个标识和这个id不对应,说明这个结构体不是这个id的,直接返回错误
  if (cand_header.magic != MAGIC_MASK || cand_header.id != id) {
    error.bits.module = MOD_FLASH;
    error.bits.errno = FLASH_CRC_ERR;
    return error;
  }
  // 如果这个结构体的长度为0,说明这个结构体为空,直接返回错误
  if (cand_header.len == 0) {
    error.bits.module = MOD_FLASH;
    error.bits.errno = FLASH_CRC_ERR;
    return error;
  }
  // 计算这个结构体的总页数,向上取整
  uint16_t page_cnt =
      (cand_header.len + payload_per_page - 1) / payload_per_page;
  // 从当前位置到开始校验每一页进行这个校验保证结构体存入内容安全
  for (uint16_t k = 0; k < page_cnt; k++) {
    uint16_t page = start_page + k;
    error = Flash_ReadData(spi, PAGE_TO_ADDR(page), (uint8_t *)&page_header,
                           sizeof(Flash_Header_t));
    if (error.all)
      return error;
    // 如果这个页的标识和这个id不对应,说明这个页不是这个id的,直接返回错误
    if (page_header.magic != MAGIC_MASK || page_header.id != id ||
        page_header.len != cand_header.len ||
        page_header.version != cand_header.version) {
      error.bits.module = MOD_FLASH;
      error.bits.errno = FLASH_CRC_ERR;
      return error;
    }
    // 找到当前这个页的有效读取位置的有效数据
    uint32_t offset = k * payload_per_page;
    // 计算当前这个页的有效数据的长度
    uint32_t remain = cand_header.len - offset;
    // 查看需要校验的长度
    uint16_t check_len = remain > payload_per_page ? payload_per_page : remain;
    error = Flash_ReadData(spi, PAGE_TO_ADDR(page) + sizeof(Flash_Header_t),
                           Page_buf, check_len);
    if (error.all)
      return error;
    // 校验这页数据内容的CRC是否正确
    uint16_t now_crc = CRC16_Calculate(Page_buf, check_len);
    if (now_crc != page_header.crc16) {
      error.bits.module = MOD_FLASH;
      error.bits.errno = FLASH_CRC_ERR;
      return error;
    }
  }
  if (ret_end_page != NULL) {
    *ret_end_page = start_page + page_cnt - 1;
  }
  return error;
}
// 前面两个方法是最简单的实现第一个版本一个结构占用一个扇区这样可以保证不同结构体之间不会相互影响
System_Error_t Flash_Config_Write(Spi_Device *spi, uint16_t index,
                                  uint8_t *data, uint32_t len) {
  System_Error_t error = {.all = 0};
  if (index > 0x7FF) {
    error.bits.module = MOD_FLASH;
    error.bits.errno = SECTOR_INDEX_LARGE;
    return error;
  }
  uint32_t addr = index << 12;
  error = Flash_Write_Sector(spi, addr, data, len);
  return error;
}
System_Error_t Flash_Config_Read(Spi_Device *spi, uint16_t index, uint8_t *data,
                                 uint32_t len) {
  System_Error_t error = {.all = 0};
  if (index > 0x7FF) {
    error.bits.module = MOD_FLASH;
    error.bits.errno = SECTOR_INDEX_LARGE;
    return error;
  }
  uint32_t addr = index << 12;

  error = Flash_ReadData(spi, addr, data, len);
  return error;
}
// 通过二分查找来实现这个查找空闲页面,mode代表查询是config的还是log的,ret存储查询结构
/*
注意这个地方我们为了保证有效,每个页前面都会加上这个header标志的,哪怕你存储的结构体是跨页面的我也是跨页面先写入
header在读取
*/
System_Error_t Flash_Find_Idle(Spi_Device *spi, uint8_t mode, uint32_t *ret) {
  int begin, end, middle;
  // 根据模式确定这个查找边界
  if (mode == CONFIG_FLASH) {
    begin = CONFIG_START_PAGE;
    end = CONFIG_END_PAGE;
  } else {
    begin = LOG_START_PAGE;
    end = LOG_END_PAGE;
  }

  *ret = 0xFFFFFFFF;
  System_Error_t error = {.all = 0};
  while (begin <= end) {
    middle = (end - begin) / 2 + begin;   // 这个地方我们是以页为基础的
    uint32_t addr = PAGE_TO_ADDR(middle); // 将页转换为地址
    Flash_Header_t flash_header;
    // 读取这一页的header
    error = Flash_ReadData(spi, addr, (uint8_t *)&flash_header,
                           sizeof(Flash_Header_t)); // 查询这个页
    if (error.all == 0) {
      if (flash_header.magic == MAGIC_MASK &&
          flash_header.id <= STORAGE_ID_MAX) { // 如果写入了
        begin = middle + 1;                    // 那么就往后继续找
      } else {
        if (flash_header.magic == 0xFFFF) { // 遇见没写入的往前找
          end = middle - 1;
          *ret = middle;
        } else { // 明明不是写入但是也不是擦除的,有问题退出
          break;
        }
      }
    } else {
      return error;
    }
  }
  if (*ret != 0xFFFFFFFF) {
    if (CONFIG_FLASH == mode) {
      flash_map.config_cur = *ret;
    } else {
      flash_map.log_cur = *ret;
    }
  } else {
    error.bits.module = MOD_FLASH;
    error.bits.errno = FLASH_CONFUSION;
  }

  return error;
}
// 擦除整个芯片回到最初状态
void Flash_Original(Spi_Device *spi) { Flash_Erase_Memory(spi, 0, ALL); }

// 去读取这个flash中的存储的映射关系记录下来
System_Error_t Flash_Enable(Spi_Device *spi, uint32_t *ret) {
  System_Error_t error = {.all = 0};
  // 先找到这个config和log的写入位置
  uint32_t log_cur = 0;
  error = Flash_Find_Idle(spi, LOG_FLASH, &log_cur);

  error = Flash_Find_Idle(spi, CONFIG_FLASH,
                          ret); // 找到这个配置的空闲页开始往回找
  if (error.all != 0) {
    return error;
  }

  uint32_t addr;
  int count = 0;
  // 从后往前读取,因为是按页存储的,所以从后往前读取,找到这个config出现的最后一次位置并记录下
  for (int i = *ret - 1; i >= 0; i--) { // 一直到页编号为0
    addr = PAGE_TO_ADDR(i);             // 将页编号换成32为地址
    Flash_Header_t flash_header;
    error = Flash_ReadData(spi, addr, (uint8_t *)&flash_header,
                           sizeof(Flash_Header_t));
    if (flash_header.magic == MAGIC_MASK) { // 读取出来
      uint16_t id = flash_header.id;
      if (id < STORAGE_ID_MAX &&
          config_version_map[id] ==
              0) { // 如果这个id还没写入就写入进去查找到结构体+1
        // 因为当前这一页其实是末尾我们需要跳到开头存储开头的位置因此算出有多少页
        uint16_t ret_page = 0;
        // 从当前这一页往前往前校验每一页的CRC是否正确
        error = Find_Last_Valid_Record(spi, id, i,
                                       &ret_page); // 跳到开始页
        if (error.all != 0) {
          return error;
        }
        // 记录下这个结构体的起始地址
        flash_map.config_addrs[id] = ret_page; // 记录下这个结构体的起始地址
        config_version_map[id] = 1; // 校验通过,记录下这个结构体的起始地址
        count++;
        if (count ==
            STORAGE_ID_MAX) { // 所有结构体找完退出,此时映射关系表已经有了
          break;
        }
      }
    } else {
      continue;
      ;
    }
  }
  // 从头到尾往前查找这个符合的结构体,校验每一页的CRC是否正确
  for (int i = 0; i <= (int)*ret; i++) { // 一直到页编号为0
    addr = PAGE_TO_ADDR(i);              // 将页编号换成32为地址
    Flash_Header_t flash_header;
    error = Flash_ReadData(spi, addr, (uint8_t *)&flash_header,
                           sizeof(Flash_Header_t));
    if (flash_header.magic == MAGIC_MASK) { // 读取出来
      uint16_t id = flash_header.id;
      // 如果这个id还没写入就写入进去查找到结构体+1
      if (id < STORAGE_ID_MAX && config_version_map[id] == 1) {
        // 因为当前这一页其实是末尾我们需要跳到开头存储开头的位置因此算出有多少页
        uint16_t ret_page = 0;
        error = Verify_Record_From_Start(spi, id, i,
                                         &ret_page); // 跳到开始页
        if (error.all != 0) {
          return error;
        }
        copy_config_addrs[id] = ret_page;
        config_version_map[id] = 2;
        count++;
        if (count ==
            STORAGE_ID_MAX) { // 所有结构体找完退出,此时映射关系表已经有了
          break;
        }
      }
    } else {
      continue;
      ;
    }
  }
  for (int i = 0; i < STORAGE_ID_MAX; i++) {
    Flash_Header_t flash_header1, flash_header2;
    uint16_t start1 = flash_map.config_addrs[i];
    uint16_t start2 = copy_config_addrs[i];
    Flash_ReadData(spi, PAGE_TO_ADDR(start1), (uint8_t *)&flash_header1,
                   sizeof(Flash_Header_t));
    Flash_ReadData(spi, PAGE_TO_ADDR(start2), (uint8_t *)&flash_header2,
                   sizeof(Flash_Header_t));
    if (config_version_map[i] == 0) {
      continue;
    }
    if (flash_header2.version > flash_header1.version) {
      flash_map.config_addrs[i] = start2;
      config_version_map[i] = flash_header2.version;
    } else {
      flash_map.config_addrs[i] = start1;
      config_version_map[i] = flash_header1.version;
    }
  }
  return error;
}
// 用来进行基础的写操作可以写LOG或者结构体,写LOG时id=STORAGE_ID_MAX,写的过程地址后移动
void Flash_Write_Base(Spi_Device *spi, uint16_t id, uint8_t *data, uint32_t len,
                      uint32_t *write_addr) {
  uint32_t payload_per_page = 256 - sizeof(Flash_Header_t);
  uint32_t page_count =
      (len + payload_per_page - 1) / payload_per_page; // 知道要想写几个页面
  if (!page_count)
    page_count = 1;
  // 每个页面都需要先写入header头,因此记录header头
  Flash_Header_t flash_header = {.id = id, .len = len, .magic = MAGIC_MASK};
  if (id < STORAGE_ID_MAX) {
    config_version_map[id] += 1;
    flash_header.version = config_version_map[id];
  }

  uint8_t *flash_ptr = (uint8_t *)(&flash_header);
  const uint16_t flash_header_size = sizeof(Flash_Header_t);
  uint8_t *write_index = data;
  uint16_t start_page =
      ADDR_TO_PAGE(*write_addr); // 更新这个结构体指向的位置,写入起始点

  while (page_count--) { // 最多写多少页
    uint16_t write_len =
        256 - flash_header_size > len ? len : 256 - flash_header_size;
    flash_header.crc16 = CRC16_Calculate(write_index, write_len);
    Flash_Write_Enable(spi);                      // 写使能
    Spi_Cs_Low(spi);                              // 拉低
    Spi_RW(spi, WRITE_DATA);                      // 发送命令
    Flash_Write_Addr(spi, *write_addr);           // 给写入地址
    for (int i = 0; i < flash_header_size; i++) { // 先吧头写进去
      Spi_RW(spi, *flash_ptr++);
    }
    flash_ptr = (uint8_t *)&flash_header;

    for (int i = 0; i < write_len; i++) { // 剩余部分写入进入
      Spi_RW(spi, *write_index++);
    }
    len -= write_len; // 长度改变
    Spi_Cs_Hight(spi);
    Flash_WaitBusy(spi);
    *write_addr += PAGE_SIZE; // 写地址更新一页
  }
  if (id < STORAGE_ID_MAX) {
    flash_map.config_addrs[id] = start_page; // 记录写入的页面位置
  }
}
// idle 复制到这个空闲区域,当前要复制的结构体的起始页面编号
System_Error_t Flash_Backup_To_Idle_Area(Spi_Device *spi, uint16_t *idle,
                                         uint16_t *start_page) {
  if (*idle == IDLE_START_PAGE) { // 如果是最初空闲说明是一次新的搬运擦除
    Flash_Erase_Memory(spi, PAGE_TO_ADDR(*idle),
                       BLOCK64); // 擦除整个空闲块
  }
  const uint16_t flash_header_size = sizeof(Flash_Header_t); // 计算值头
  System_Error_t error = {.all = 0};
  Flash_Header_t flash_header;
  error =
      Flash_ReadData(spi, PAGE_TO_ADDR(*start_page), (uint8_t *)&flash_header,
                     flash_header_size); // 读出这个页面的头
  uint32_t payload_per_page = 256 - sizeof(Flash_Header_t);
  uint16_t jump_page = (flash_header.len + payload_per_page - 1) /
                       payload_per_page; // 这个结构体要搬运多少页
  uint16_t write_page = (*idle);
  uint16_t read_page = (*start_page);
  for (int i = 0; i < jump_page; i++) {
    error = Flash_ReadData(spi, PAGE_TO_ADDR(read_page + i), Page_buf, 256);
    if (error.all)
      return error;
    error = Flash_Write_PageRaw(spi, PAGE_TO_ADDR(write_page + i), Page_buf,
                                256); // 读出来写回
    if (error.all)
      return error;
  }

  flash_map.config_addrs[flash_header.id] = write_page; // 记录写入的页面位置
  *start_page = write_page;
  *idle = write_page + jump_page; // 更新这个写入后的页面编号
  return error;
}
// 读取结构体的头信息,并计算出结构体的页数
static int Flash_GC_Get_Record_Info(Spi_Device *spi, uint16_t start_page,
                                    Flash_Header_t *header,
                                    uint16_t *page_count) {
  System_Error_t error = Flash_ReadData(
      spi, PAGE_TO_ADDR(start_page), (uint8_t *)header, sizeof(Flash_Header_t));
  if (error.all != 0) {
    return 0;
  }
  uint32_t payload_per_page = PAGE_SIZE - sizeof(Flash_Header_t);
  *page_count =
      (uint16_t)((header->len + payload_per_page - 1U) / payload_per_page);

  return 1;
}

/* 收集并排序有效结构体 */
static void Flash_GC_Prepare_State(void) {
  flash_gc.valid_count = 0;
  // 找出有效结构体的起始页面编号
  for (uint16_t i = 0; i < STORAGE_ID_MAX; i++) {
    if (config_version_map[i] == 0) {
      continue;
    }
    begins[flash_gc.valid_count++] = flash_map.config_addrs[i];
  }
  // 对有效结构体的起始页面编号排序
  for (uint16_t i = 0; i + 1 < flash_gc.valid_count; i++) {
    for (uint16_t j = i + 1; j < flash_gc.valid_count; j++) {
      if (begins[i] > begins[j]) {
        uint16_t temp = begins[i];
        begins[i] = begins[j];
        begins[j] = temp;
      }
    }
  }
  flash_gc.index = 0;
  flash_gc.current_page = CONFIG_START_PAGE;
  flash_gc.copied_pages = 0;
  if (flash_gc.valid_count == 0) {
    flash_map.config_cur = CONFIG_START_PAGE;
    flash_gc.state = FLASH_GC_ERASE_REST;
  } else {
    flash_gc.state = FLASH_GC_BLOCK_ERASE;
  }
}

/* 备份当前64KB范围内的数据并启动擦除 */
static void Flash_GC_Block_Erase_State(Spi_Device *spi) {
  const uint16_t block_pages = (uint16_t)(BLOCK_SIZE / PAGE_SIZE);
  // 擦除以64KB为单位,我们需要计算出这个64KB的起始页面编号
  uint16_t block_start = flash_gc.current_page & ~(block_pages - 1U);
  uint16_t block_end = block_start + block_pages;
  if (Flash_Is_Busy(spi)) {
    return;
  }
  uint16_t copy_index = IDLE_START_PAGE;
  // 遍历有效结构体的起始页面编号
  for (uint16_t j = flash_gc.index; j < flash_gc.valid_count; j++) {
    Flash_Header_t header;
    uint16_t record_pages;
    // 读取结构体的头信息,并计算出结构体的页数
    if (0 == Flash_GC_Get_Record_Info(spi, begins[j], &header, &record_pages)) {
      flash_gc.state = FLASH_GC_IDLE;
      return;
    }
    uint16_t record_start = begins[j];
    uint16_t record_end = record_start + record_pages;
    // 判断结构体首尾是否与当前64KB范围重叠,如果有要进行复制到空闲区
    if (record_start < block_end && record_end > block_start) {
      Flash_Backup_To_Idle_Area(spi, &copy_index, &begins[j]);
    }
  }
  // 启动擦除
  if (!Flash_Erase_Start(spi, PAGE_TO_ADDR(block_start), BLOCK64)) {
    flash_gc.state = FLASH_GC_IDLE;
    return;
  }
  // 有了空闲就可以搬运了
  flash_gc.state = FLASH_GC_WAIT_ERASE;
}
/* 等待当前擦除完成 然后开始搬运了 */
static void Flash_GC_Wait_Erase_State(Spi_Device *spi) {
  if (Flash_Is_Busy(spi)) {
    return;
  }
  if (flash_gc.index < flash_gc.valid_count) {
    flash_gc.state = FLASH_GC_COMPACT;
  } else {
    flash_gc.state = FLASH_GC_ERASE_REST;
  }
}
// 向已经擦除的64KB块中搬运有效结构体
static void Flash_GC_Compact_State(Spi_Device *spi) {
  const uint16_t block_pages = (uint16_t)(BLOCK_SIZE / PAGE_SIZE);
  // 当前64KB范围
  uint16_t block_start = flash_gc.current_page & ~(block_pages - 1U);
  uint16_t block_end = block_start + block_pages;
  // 1. 优先处理上一次没有搬完的结构体
  if (flash_gc.copied_pages != 0) {
    Flash_Header_t header;
    uint16_t total_pages;
    // 读取当前结构体的头信息,并计算出结构体的页数
    if (!Flash_GC_Get_Record_Info(spi, begins[flash_gc.index], &header,
                                  &total_pages)) {

      flash_gc.state = FLASH_GC_IDLE;
      return;
    }
    // 先搬运上一次剩余的结构体
    while (flash_gc.copied_pages < total_pages &&
           flash_gc.current_page < block_end) {
      uint32_t read_addr =
          PAGE_TO_ADDR(begins[flash_gc.index] + flash_gc.copied_pages);
      uint32_t write_addr = PAGE_TO_ADDR(flash_gc.current_page);
      Flash_ReadData(spi, read_addr, Page_buf, PAGE_SIZE);
      Flash_Write_PageRaw(spi, write_addr, Page_buf, PAGE_SIZE);
      flash_gc.copied_pages++;
      flash_gc.current_page++;
    }
    // 当前结构体搬运完成
    if (flash_gc.copied_pages == total_pages) {
      flash_map.config_addrs[header.id] = flash_gc.current_page - total_pages;
      flash_gc.index++;
      flash_gc.copied_pages = 0;
    }
    // 当前64KB已经写满
    if (flash_gc.current_page >= block_end) {
      flash_gc.state = FLASH_GC_BLOCK_ERASE;
    }
    return;
  }
  // 2. 开始搬运新的结构体
  while (flash_gc.index < flash_gc.valid_count &&
         flash_gc.current_page < block_end) {
    Flash_Header_t header;
    uint16_t total_pages;
    // 读取当前结构体的头信息,并计算出结构体的页数
    if (!Flash_GC_Get_Record_Info(spi, begins[flash_gc.index], &header,
                                  &total_pages)) {
      flash_gc.state = FLASH_GC_IDLE;
      return;
    }
    // 当前结构体开始搬运
    while (flash_gc.copied_pages < total_pages &&
           flash_gc.current_page < block_end) {
      uint32_t read_addr =
          PAGE_TO_ADDR(begins[flash_gc.index] + flash_gc.copied_pages);
      uint32_t write_addr = PAGE_TO_ADDR(flash_gc.current_page);
      Flash_ReadData(spi, read_addr, Page_buf, PAGE_SIZE);
      Flash_Write_PageRaw(spi, write_addr, Page_buf, PAGE_SIZE);
      flash_gc.current_page++;
      flash_gc.copied_pages++;
    }
    // 当前结构体搬运完成
    if (flash_gc.copied_pages == total_pages) {
      flash_map.config_addrs[header.id] = flash_gc.current_page - total_pages;
      flash_gc.index++;
      flash_gc.copied_pages = 0;
    }
    // 64kb已经写满，继续处理下一个64KB
    if (flash_gc.current_page >= block_end) {
      flash_gc.state = FLASH_GC_BLOCK_ERASE;
      return;
    }
  }
  // 所有有效结构体搬运完成
  if (flash_gc.index >= flash_gc.valid_count) {
    flash_map.config_cur = flash_gc.current_page;
    // 后续进入剩余空间擦除
    flash_gc.current_page = (flash_gc.current_page + SECTOR_PAGE_COUNT - 1U) &
                            ~(SECTOR_PAGE_COUNT - 1U);

    flash_gc.state = FLASH_GC_ERASE_REST;
  }
}
/* 擦除有效数据后面的剩余区域 */
static void Flash_GC_Erase_Rest_State(Spi_Device *spi) {
  if (flash_gc.current_page >= CONFIG_END_PAGE) {
    flash_gc.state = FLASH_GC_DONE;
    return;
  }
  if (Flash_Is_Busy(spi)) {
    return;
  }
  uint32_t erase_addr = PAGE_TO_ADDR(flash_gc.current_page);
  // 剩余区域直接按照64KB块擦除
  if (!Flash_Erase_Start(spi, erase_addr, BLOCK64)) {
    return;
  }
  // 记录下一块位置
  flash_gc.current_page += BLOCK_SIZE / PAGE_SIZE;
  flash_gc.state = FLASH_GC_WAIT_ERASE;
}

/* 主循环推进接口 */
void Flash_GC_Loop(Spi_Device *spi) {
  switch (flash_gc.state) {
  case FLASH_GC_PREPARE:
    Flash_GC_Prepare_State();
    break;

  case FLASH_GC_BLOCK_ERASE:
    Flash_GC_Block_Erase_State(spi);
    break;

  case FLASH_GC_WAIT_ERASE:
    Flash_GC_Wait_Erase_State(spi);
    break;

  case FLASH_GC_COMPACT:
    Flash_GC_Compact_State(spi);
    break;

  case FLASH_GC_ERASE_REST:
    Flash_GC_Erase_Rest_State(spi);
    break;

  case FLASH_GC_IDLE:
  case FLASH_GC_DONE:
  default:
    break;
  }
}
// log写完回到起点的时候
void Flash_Begin_Log(Spi_Device *spi) {
  int copy_start_page = flash_map.log_cur - LOG_MAX_COUNT;
  uint32_t write_addr = PAGE_TO_ADDR(LOG_START_PAGE); // 给出起始地址
  uint32_t read_addr = PAGE_TO_ADDR(copy_start_page); // 读的起始地址
  uint32_t erase_flag = 0;
  for (int i = 0; i < LOG_MAX_COUNT; i++) { // 最多多少条log复制即可
    if (erase_flag == 0) {
      Flash_Erase_Memory(spi, write_addr, BLOCK64);
      erase_flag = 1;
    }
    Flash_ReadData(spi, read_addr, Page_buf, 256); // 从起始地读
    read_addr += 0x100;
    Flash_Write_PageRaw(spi, write_addr, Page_buf, PAGE_SIZE);
    write_addr += PAGE_SIZE;          // 读出来写回
    if ((write_addr & 0xFFFF) == 0) { // 到一个新的块
      erase_flag = 0;
    }
  }
  flash_map.log_cur = ADDR_TO_PAGE(write_addr);
  uint16_t write_page = flash_map.log_cur;
  uint16_t erase_page =
      (write_page + SECTOR_PAGE_COUNT - 1) & ~(SECTOR_PAGE_COUNT - 1);
  while (erase_page < LOG_END_PAGE) {
    uint32_t erase_addr = PAGE_TO_ADDR(erase_page);
    if ((erase_addr & (BLOCK_SIZE - 1)) == 0 &&
        (erase_addr + BLOCK_SIZE) <= PAGE_TO_ADDR(LOG_END_PAGE)) {
      Flash_Erase_Memory(spi, erase_addr, BLOCK64);
      erase_addr += BLOCK_SIZE;
    } else {
      Flash_Erase_Memory(spi, erase_addr, SECTOR);
      erase_addr += SECTOR_SIZE;
    }
    erase_page = ADDR_TO_PAGE(erase_addr);
  }
}
System_Error_t Flash_Write_Data(Spi_Device *spi, uint16_t id, uint8_t *data,
                                uint32_t len, uint8_t mode) {
  System_Error_t error = {.all = 0};
  if (flash_gc.state != FLASH_GC_IDLE) {
    flash_event[flash_event_index].id = id;
    flash_event[flash_event_index].len = len;
    flash_event[flash_event_index].data = data;
    Event_Push(FLASH_EVENT, &flash_event[flash_event_index]);
    flash_event_index = (flash_event_index + 1) & 3;
    return error;
  }
  uint32_t payload_per_page = 256 - sizeof(Flash_Header_t);
  uint32_t page = (len + payload_per_page - 1) / (payload_per_page);

  uint16_t write_page;
  if (mode == CONFIG_FLASH) {
    write_page = flash_map.config_cur;
    if (write_page + page > CONFIG_END_PAGE) {
      Flash_GC_Start();
      error = Flash_Begin_Config(spi);
    }
  }
  if (mode == LOG_FLASH) {
    write_page = flash_map.log_cur;
    if (write_page + page > LOG_END_PAGE) {
      Flash_Begin_Log(spi);
    }
  }
  if (mode == CONFIG_FLASH) {
    uint32_t config_write_addr = PAGE_TO_ADDR(flash_map.config_cur);
    Flash_Write_Base(spi, id, data, len, &config_write_addr);
    flash_map.config_cur = (config_write_addr >> 8) & 0xFFFF;
  } else {
    uint32_t log_write_addr = PAGE_TO_ADDR(flash_map.log_cur);
    Flash_Write_Base(spi, id, data, len, &log_write_addr);
    flash_map.log_cur = ADDR_TO_PAGE(log_write_addr);
  }
  return error;
}
System_Error_t Flash_Read_Config(Spi_Device *spi, uint16_t id, uint8_t *data,
                                 uint32_t len) {
  System_Error_t error = {.all = 0};
  uint32_t payload_per_page = 256 - sizeof(Flash_Header_t);
  uint32_t page = (len + payload_per_page - 1) / (payload_per_page);
  if (id >= STORAGE_ID_MAX || config_version_map[id] == 0) {
    error.bits.module = MOD_FLASH;
    error.bits.errno = FLASH_NOT_FOUND;
    return error;
  }
  // 先确定header大小
  const uint16_t flash_header_size = sizeof(Flash_Header_t);
  uint16_t read_page = flash_map.config_addrs[id];
  error = Find_Last_Valid_Record(spi, id, read_page + page - 1,
                                 &read_page); // 跳到开始页
  if (error.all != 0) {
    return error;
  }
  while (page--) {
    uint32_t read_addr = PAGE_TO_ADDR(read_page);
    Spi_Cs_Low(spi);                              // 拉低
    Spi_RW(spi, READ_DATA);                       // 发送命令
    Flash_Write_Addr(spi, read_addr);             // 给读地址
    for (int i = 0; i < flash_header_size; i++) { // 先吧头读走
      Spi_RW(spi, READ_MASK);
    }
    uint16_t read_len =
        256 - flash_header_size > len ? len : 256 - flash_header_size;
    for (int i = 0; i < read_len; i++, data++) { // 剩余部读出
      *data = Spi_RW(spi, READ_MASK);
    }
    len -= read_len; // 长度改变
    Spi_Cs_Hight(spi);
    read_page += 1;
  }
  return error;
}
System_Error_t Flash_Read_LOG(Spi_Device *spi, uint8_t *data, uint32_t len,
                              uint8_t mode, uint16_t count) {
  // 先确定header大小
  const uint16_t flash_header_size = sizeof(Flash_Header_t);
  System_Error_t error = {.all = 0};
  uint16_t read_page = flash_map.log_cur - count;
  for (int i = read_page; i < flash_map.log_cur; i++) {
    uint32_t read_addr = PAGE_TO_ADDR(i);
    Spi_Cs_Low(spi);                              // 拉低
    Spi_RW(spi, READ_DATA);                       // 发送命令
    Flash_Write_Addr(spi, read_addr);             // 给读地址
    for (int i = 0; i < flash_header_size; i++) { // 先吧头读走
      Spi_RW(spi, READ_MASK);
    }
    uint16_t read_len =
        256 - flash_header_size > len ? len : 256 - flash_header_size;
    for (int i = 0; i < read_len; i++, data++) { // 剩余部读出
      *data = Spi_RW(spi, READ_MASK);
    }
    len -= read_len; // 长度改变
    Spi_Cs_Hight(spi);
  }
  return error;
}