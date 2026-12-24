import os
import sys
import time
import random
import math
import global_vars

import pygame
import pygame.gfxdraw
from pygame.locals import *

## scaled for 480*320
## 4 gauges per row
## 4 rows

class Gauge:
    
    def __init__(self,screen,direction,x,y,c):
        self.screen = screen
        self.x=x
        self.y=y
        self.h=100
        self.w=150
        self.rgb=pygame.Color(c[0],c[1],c[2])

        self.font = pygame.font.SysFont('dejavusansmono', 40, bold=True)
        self.font2 = pygame.font.SysFont('dejavusansmono', 32, bold=True)

        self.rect=pygame.Rect(self.x, self.y, self.w , self.h)

        if direction == "left":
            p1=(x,y+(self.h/2))
            p2=(x+self.w,y)
            p3=(x+self.w,y+self.h)
        elif direction == "right":
            
            p1=(x,y)
            p2=(x,y+self.h)
            p3=(x+self.w,y+(self.h/2))
        self.points=(p1,p2,p3)
        pass



    def get_height(self):
        return self.h

    def get_width(self):
        return self.w

    def get_rect(self):
        return self.rect

    def draw(self):
        
        pygame.draw.polygon(self.screen, self.rgb, self.points)

        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(self.screen, pygame.Color(255,0,255), self.rect, 1)
        
        
       