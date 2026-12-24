import os
import sys
import time
import random
import math
import pygame
from pygame.locals import *
import vars
import gpsnav
from dashboards import dash1,dash2,dash3,dash4


##Start can thread

vars.init()
gpsnav.init()


pygame.init()

info = pygame.display.Info()
print(info)

pygame.display.set_caption('MX5NC_dash_pi')

## set default screen : 640*480 black
flags=pygame.FULLSCREEN

window=(480,320)

#screen = pygame.display.set_mode(window)
#[xmax,ymax]=screen.get_size()
#screen.fill((0, 0, 0))
#pygame.display.update()


bg=pygame.Surface(window)


## Create status bar font
font_small = pygame.font.SysFont('dejavusansmono', 15, bold=True)

## Create dashboards
d1=dash1.dash(bg)
d2=dash2.dash(bg)
d3=dash3.dash(bg)
d4=dash4.dash(bg)

## Default display
current_screen=4
current_dash=d4
draw_border=False
## Start clock and main loop
clock = pygame.time.Clock()
running=True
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
        elif event.type == MOUSEBUTTONUP:
            print(f"click X={pygame.mouse.get_pos()[0]} Y={pygame.mouse.get_pos()[1]}")
    
    ## Erase dash 
    bg.fill((0,0,0))
    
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

    current_dash.set_draw_border(draw_border)    

    #screen.blit(bg,(0,0))
    
    ## Display status bar
    str=f'{int(clock.get_fps())} FPS / {clock.get_time()} ms'
    img_elapsed = font_small.render(str, True, pygame.Color("white"))
    #screen.blit(img_elapsed,(screen.get_width()-img_elapsed.get_width(),300))
    
    #print(str)
    
    #pygame.display.flip()
    clock.tick(20)
    

## Kill threads

vars.stop()
    
