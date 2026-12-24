#include "screenshot.h"
#include "lvgl/src/libs/lodepng/lodepng.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

bool screenshot_create(lv_obj_t * obj)
{
  lv_draw_buf_t * snapshot = lv_snapshot_take(obj, LV_COLOR_FORMAT_NATIVE);

    char filename[1024];
    char strdate[20];
    time_t now;
    struct tm *tm_info;

    /*
    16-bit color depth:
      Byte 0: Green 3 lower bit, Blue 5 bit
      Byte 1: Red 5 bit, Green 3 higher bit
    */


    if(snapshot)
    {



        size_t pixel_count = (size_t)snapshot->header.w * snapshot->header.h;
        uint8_t * buf_rgb888 = malloc(pixel_count * 3);
        if(buf_rgb888 == NULL) {
          printf("PNG save failed: RGB buffer allocation failed\n");
          lv_draw_buf_destroy(snapshot);
          return false;
        }


        for(uint32_t y = 0; y < snapshot->header.h; y++) {
          const uint16_t * row = (const uint16_t *)(snapshot->data + y * snapshot->header.stride);
          for(uint32_t x = 0; x < snapshot->header.w; x++) {
            uint16_t c = row[x];
            size_t output_index = ((size_t)y * snapshot->header.w + x) * 3;
            buf_rgb888[output_index + 0] = ((c >> 11) & 0x1F) << 3;
            buf_rgb888[output_index + 1] = ((c >> 5) & 0x3F) << 2;
            buf_rgb888[output_index + 2] = (c & 0x1F) << 3;
          }
        }



        memset(filename, 0, sizeof(filename));
        memset(strdate, 0, sizeof(strdate));

        time(&now);
        tm_info=localtime(&now);
        strftime(strdate,sizeof(strdate),"%Y%m%d-%H%M%S",tm_info);


            sprintf(filename,"/data/screen_%s.png",strdate);


        unsigned int error = lodepng_encode24_file(filename, buf_rgb888, snapshot->header.w, snapshot->header.h);
        if(error == 0) printf("PNG saved: %s\n", filename);
        else printf("PNG save failed: %s (error %u: %s)\n", filename, error, lodepng_error_text(error));
      // lodepng_encode24_file(filename, snapshot->data, snapshot->header.w, snapshot->header.h);

        free(buf_rgb888);
        lv_draw_buf_destroy(snapshot);
        return error == 0;
    }

    return false;
}