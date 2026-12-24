import os
import sys
import time
import random
import math
from datetime import datetime
import pygame
from pygame.locals import *
import vars
import gpsnav
from dashboards import dash1,dash2,dash3,dash4

# tested on: 
# raspberry pi 3
# python 3.7.3
# pygame 1.9.4
# python3-wrapt
# python3-psutil

# spi screen :   fbcp-ili9341
#hdmi_group=2
#hdmi_mode=87
#hdmi_cvt=320 240 60 1 0 0 0
#hdmi_force_hotplug=1
#disable dtoverlay=vc4-fkms-v3d
#compile : cmake -DSPI_BUS_CLOCK_DIVISOR=10 -DDISPLAY_ROTATE_180_DEGREES=ON  -DSTATISTICS=0  -DWAVESHARE35B_ILI9486=ON for a Waveshare 3.5" 480x320 ILI9486 display.
# python-can 3.0.0 : ip link set can0 type can bitrate 500000 ; ip link set dev can0 up

# test receive ECU response OBD2 : candump can0,7E8:FFF


#gps : buster backport
# gpsd 3.22
# python3 gps and ubxtools
# gpsctl -c 0.5 = 2 Hz




pygame.init()

info = pygame.display.Info()
print(info)

pygame.display.set_caption('MX5NC_dash_pi')

## set default screen : 640*480 black
flags=pygame.FULLSCREEN

window=(480,320)

screen = pygame.display.set_mode(window)
[xmax,ymax]=screen.get_size()
screen.fill((0, 0, 0))

## TODO initialization screen here

pygame.display.update()


bg=pygame.Surface(window)


## Create status bar font
font_small = pygame.font.SysFont('dejavusansmono', 15, bold=True)


vars.init()
gpsnav.init()


## Create dashboards
d1=dash1.dash(bg)
d2=dash2.dash(bg)
d3=dash3.dash(bg)
d4=dash4.dash(bg)

## Default display
current_screen=1
current_dash=d1
draw_border=False
## Start clock and main loop
clock = pygame.time.Clock()
running=True

flag_screenshot=False

while running:
    
    ## Process the events
    for event in pygame.event.get():
        if event.type == pygame.QUIT:
            running=False
        elif event.type == KEYUP:
            if event.key == K_ESCAPE:
                running = False
            if event.key == K_LEFT or event.key == K_KP4:
                current_screen=current_screen-1
                if current_screen<=0:
                    current_screen=4
            if event.key == K_RIGHT or event.key == K_KP6:
                current_screen=current_screen+1
                if current_screen > 4:
                    current_screen=1
            if event.key == K_KP_MINUS :
                if draw_border==False:
                    draw_border=True
                else:
                    draw_border=False

            if event.key == K_UP or event.key == K_KP8:
                vars.increase_rate()

            if event.key == K_DOWN or event.key == K_KP2:
                vars.decrease_rate()

            if event.key == K_KP5 or event.key == K_p:
                flag_screenshot=True

            if event.key == K_KP0 or event.key == K_r:
                if vars.flag_record==False:
                    vars.start_record()
                else:
                    vars.stop_record()


        elif event.type == MOUSEBUTTONUP:
            print(f"click X={pygame.mouse.get_pos()[0]} Y={pygame.mouse.get_pos()[1]}")
    
    ## Erase dash 
    bg.fill((0,0,0))
    
    current_dash.set_draw_border(draw_border)    

    if current_screen==1:
        d1.display()
        current_dash=d1
    elif current_screen==2:
        d2.display()
        current_dash=d2
    elif current_screen==3:
        d3.display()
        current_dash=d3
    elif current_screen==4:
        d4.display()
        current_dash=d4
    else:
        print("Unknown screen")

    

    screen.blit(bg,(0,0))
    
    if vars.flag_record==True:
        pygame.draw.rect(screen, pygame.Color(255,0,0), [0, 0, xmax, ymax], 8)
    if flag_screenshot == True:
        pygame.draw.rect(screen, pygame.Color(0,255,0), [0, 0, xmax, ymax], 8)

    ## Display status bar
    str=f'{int(clock.get_fps())} FPS / {clock.get_time()} ms'
    img_elapsed = font_small.render(str, True, pygame.Color("white"))
    screen.blit(img_elapsed,(screen.get_width()-img_elapsed.get_width(),300))
    


    pygame.display.flip()

    if flag_screenshot == True:
        date=datetime.now().strftime('%Y%m%d-%H%M%S')
        filename=f"dash_{date}.jpg"
        pygame.image.save(screen,filename)
        flag_screenshot= False

        


    clock.tick(20) ## FPS
    

## Kill threads

vars.stop()
gpsnav.stop()

    
