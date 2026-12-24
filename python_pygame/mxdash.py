import os
import sys
import time
import random
import math
from datetime import datetime
from dateutil import parser
import pygame
from pygame.locals import *
import vars
import gpsnav
import global_vars
import touchscreen
import status_bar as sb
from dashboards import dash1,dash2,dash3,dash4,dash5,dash6
import traceback

FPS=12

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

# apt install kmscube

#gps : buster backport
# gpsd 3.22
# python3 gps and ubxtools
# gpsctl -c 0.5 = 2 Hz


## Profile: python3 -m cProfile -o log.pro ./mxdash.py

gpsnav.init()
vars.init()
touchscreen.init()

pygame.init()

info = pygame.display.Info()
print(info)

pygame.display.set_caption('MX5NC_dash_pi')

## set default screen : 640*480 black
flags=pygame.FULLSCREEN
flags=0

window=(1280,800)
try:
    screen = pygame.display.set_mode(window,flags,16)
except Exception as e:
    print(type(e))
    print(traceback.format_exc())
    global_vars.running=False
    exit(1)
    
[xmax,ymax]=screen.get_size()



print("first surface")

bg=pygame.Surface(window)


## Create status bar font
font_small = pygame.font.SysFont('dejavusansmono', 20, bold=True)
font = pygame.font.SysFont('dejavusansmono', 30, bold=True)
dashs = []
dashs.append(dash1.dash(bg))
dashs.append(dash2.dash(bg))
dashs.append(dash3.dash(bg))
#dashs.append(dash4.dash(bg))
#dashs.append(dash5.dash(bg))
#dashs.append(dash6.dash(bg))
current_screen=1

surface_sb=pygame.Surface((630,100))
surface_status=pygame.Surface((1280,100))

status_buttons=sb.dash(surface_sb)


## Start clock and main loop
clock = pygame.time.Clock()

dump_pids=False
flag_screenshot=False
set_pause=False

click_X=0
click_Y=0

nb_rx_ps=[0]*9
old_nb_rx=[0]*9
nb_tx_ps=[0]*9
old_nb_tx=[0]*9

gps_time=None
old_time=int(time.time()*1000)
ready=False

#pygame.event.set_allowed(pygame.QUIT,pygame.KEYUP,pygame.MOUSEBUTTONUP,pygame.USEREVENT)

if touchscreen.touchscreen_found:
    pygame.event.set_blocked(pygame.MOUSEMOTION)
    pygame.event.set_blocked(pygame.MOUSEBUTTONUP)
    pygame.mouse.set_visible(0) # Hide cursor here

mean_frame_duration=0
total_frame_duration=0
nb_frames=0

nb_PIDS=vars.count_PIDS(0)

while global_vars.running:
    
    t0=time.time_ns()
    nb_frames=nb_frames+1

    ## Process the events
    for event in pygame.event.get():
        if event.type == pygame.QUIT:
            global_vars.running=False
        elif event.type == KEYUP:
            if event.key == K_ESCAPE:
                global_vars.running = False
            if event.key == K_SPACE:
                if set_pause==False:
                    set_pause=True
                else:
                    set_pause=False
            if event.key == K_d:
                if dump_pids==False:
                    dump_pids=True
                else:
                    dump_pids=False
                vars.set_dump_pids(dump_pids)
            if event.key == K_LEFT or event.key == K_KP4:
                current_screen=current_screen-1
                if current_screen<=0:
                    current_screen=len(dashs)
            if event.key == K_RIGHT or event.key == K_KP6:
                current_screen=current_screen+1
                if current_screen > len(dashs):
                    current_screen=1
            if event.key == K_KP_MINUS :
                if global_vars.draw_border==False:
                    global_vars.draw_border=True
                else:
                    global_vars.draw_border=False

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
            click_X=pygame.mouse.get_pos()[0]
            click_Y=pygame.mouse.get_pos()[1]
        elif event.type == USEREVENT:
            print(f"USEREVENT: {event.X} {event.Y}")
            click_X=event.X
            click_Y=event.Y
           

    if(click_X!=0 or click_Y!=0):
        ## check which button
        sbx=click_X-260
        sby=click_Y-(screen.get_height()-surface_sb.get_height())
        click_X=0
        click_Y=0
        button_number=status_buttons.get_button(sbx,sby)

        if button_number==1:
            print("REC pressed")
            if vars.flag_record==False:
                vars.start_record()
            else:
                vars.stop_record()
        elif button_number==2:
            print("Screenshot pressed")
            flag_screenshot=True
        elif button_number==3:
            print("Left pressed")
            current_screen=current_screen-1
            if current_screen<=0:
                current_screen=len(dashs)
        elif button_number==4:
            print("Right pressed")
            current_screen=current_screen+1
            if current_screen > len(dashs):
                current_screen=1



    vars.set_pause(set_pause)

    
    if set_pause==False:

        
        ## Erase dash 
        bg.fill((0,0,0))
        

        try:
            dashs[current_screen-1].display()
        except Exception as e:
            print(type(e))
            print(traceback.format_exc())
            global_vars.running=False
            break

        ## Number of PIDS per sec
        
        currtime=int(time.time()*1000)
        delta=currtime-old_time
        ## Every seconds
        if(delta>1000):
            
            nb_rx=vars.stats["nb_rx"]
            nb_tx=vars.stats["nb_tx"]

            nb_rx_ps[0]=int(1000*(nb_rx-old_nb_rx[0])/(delta))
            nb_tx_ps[0]=int(1000*(nb_tx-old_nb_tx[0])/(delta))

            old_nb_rx[0]=nb_rx
            old_nb_tx[0]=nb_tx


            for i in range(1,9,1):
                nb_rx=vars.stats_samples_group[i]["nb_rx"]
                nb_tx=vars.stats_samples_group[i]["nb_tx"]

                #print(f"{i} {nb_rx} {nb_tx}")

                nb_rx_ps[i]=int(1000*(nb_rx-old_nb_rx[i])/(delta))
                nb_tx_ps[i]=int(1000*(nb_tx-old_nb_tx[i])/(delta))
                
                old_nb_rx[i]=nb_rx
                old_nb_tx[i]=nb_tx

            
            old_time=currtime

            
            
            surface_status.fill((0,0,0))

            ## Update GPS status
            if gpsnav.gpstime_sync == False:
                ready=False
                strgps=f'Waiting GPS time...'
                
            else:
                ready=True
                strgps=f'GPS time synced'
            status_buttons.update_ready_status(ready)

            try:
                with open("/sys/class/hwmon/hwmon0/temp1_input", "r") as f:
                    temp=int(int(f.readline())/1000)
            except:
                temp="-"

            try:
                with open("/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq", "r") as f:
                    freq=int(int(f.readline())/1000)
            except:
                freq="-"





            pi_time=datetime.now()
            surface_status.blit(font.render(f"{pi_time.strftime('%Y %m %d')}", True, pygame.Color("white")),(30,0))
            surface_status.blit(font.render(f"{pi_time.strftime('%H:%M:%S')}", True, pygame.Color("white")),(30,32))
            
            mean_frame_duration=round((total_frame_duration/nb_frames)/(1000000),2)
            ## Display status text
            str=f'{mean_frame_duration}ms/f | {int(clock.get_fps())} FPS | {clock.get_time()} ms'
            img_elapsed = font_small.render(str, True, pygame.Color("white"))
            surface_status.blit(img_elapsed,(surface_status.get_width()-img_elapsed.get_width()-10,70))

            str=f'{freq}MHz|{temp}°C|{nb_rx_ps[0]}-{nb_tx_ps[0]} PIDS/s'
            img_elapsed = font_small.render(str, True, pygame.Color("white"))
            surface_status.blit(img_elapsed,(surface_status.get_width()-img_elapsed.get_width()-10,5))

            str=f'{nb_PIDS} PIDS | {nb_rx_ps[1]} {nb_rx_ps[2]} {nb_rx_ps[3]} {nb_rx_ps[4]}'
            img_elapsed = font_small.render(str, True, pygame.Color("white"))
            surface_status.blit(img_elapsed,(surface_status.get_width()-img_elapsed.get_width()-10,35))

       
            img_elapsed = font_small.render(strgps, True, pygame.Color("white"))
            surface_status.blit(img_elapsed,(5,70))

            nb_frames=0
            total_frame_duration=0

        ## display dash
        screen.blit(bg,(0,0))
        
        ## Add status bar
        surface_status.blit(surface_sb,(275,0))
        screen.blit(surface_status,(0,700))

        ## Draw record frame
        if vars.flag_record==True:
            pygame.draw.rect(screen, pygame.Color(255,0,0), [0, 0, xmax, ymax], 8)

        ## Draw screenshot frame
        if flag_screenshot == True:
            pygame.draw.rect(screen, pygame.Color(0,255,0), [0, 0, xmax, ymax], 8)


        ## Draw status bar hline
        pygame.draw.line(screen,pygame.Color(150,150,150),(0,700),(1280,700),2)


        ## Finally display
        #pygame.display.flip()
        pygame.display.update()


    if flag_screenshot == True:
        date=datetime.now().strftime('%Y%m%d-%H%M%S')
        filename=f"dash_{date}.jpg"
        pygame.image.save(screen,filename)
        flag_screenshot= False

     
    t1=time.time_ns()

    total_frame_duration=total_frame_duration+(t1-t0)

    clock.tick(FPS) ## FPS
    
    

## Kill threads
print("end main")
vars.stop()
gpsnav.stop()
touchscreen.stop()



    
