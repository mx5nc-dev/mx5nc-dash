/**
* @file lv_image_header_cache.h
*
 */

#ifndef LV_IMAGE_HEADER_CACHE_H
#define LV_IMAGE_HEADER_CACHE_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/

#include "../../lv_types.h"

/*********************
 * GLOBAL PROTOTYPES
 *********************/

lv_result_t lv_image_header_cache_init(uint32_t count);
void lv_image_header_cache_resize(uint32_t count, bool evict_now);
void lv_image_header_cache_drop(const void * src);
bool lv_image_header_cache_is_enabled(void);
lv_iter_t * lv_image_header_cache_iter_create(void);
void lv_image_header_cache_dump(void);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif /*LV_IMAGE_HEADER_CACHE_H*/