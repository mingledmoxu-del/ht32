#ifndef __HT32_EEPROM_CONFIG_H
#define __HT32_EEPROM_CONFIG_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "ht32.h"

/* EEPROM 模拟配置 */
#define EEPROM_EMU_SEQUENTIAL_ADDR                (1)  
#define EEPROM_EMU_LENGTH                         (4)  
#define EEPROM_EMU_START_NUM                      (2)  
#define EEPROM_EMU_START_ADDR                     (LIBCFG_FLASH_SIZE - LIBCFG_FLASH_PAGESIZE * EEPROM_EMU_START_NUM)

#ifdef __cplusplus
}
#endif

#endif
