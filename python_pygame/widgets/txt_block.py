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
    
    def __init__(self, screen,title,unit, pos,w=None):
        self.screen = screen
        self.x0= pos[0]
        self.y0= pos[1]
        self.title=title
        self.unit=unit
        self.font_value=pygame.font.SysFont('dejavusansmono', 50, bold=True)  ## Value
        self.font_title=pygame.font.SysFont('dejavusansmono', 35, bold=True)  ## Title
        self.font_enum=pygame.font.SysFont('dejavusansmono', 40, bold=True)
        self.font_unit=pygame.font.SysFont('dejavusansmono', 25, bold=True,italic=True) ## Unit
        self.precision=1

        self.height=5+self.font_title.get_height()+self.font_value.get_height()+5
        
        if w != None:
            self.width=w
        else:
            self.width=180

        self.rect=pygame.Rect(self.x0, self.y0, self.width , self.height)
        
        self.txt_title=self.font_title.render(f'{self.title}', True, pygame.Color(191, 191, 36))
        self.txt_unit=self.font_unit.render(f'{self.unit}', True,pygame.Color(63, 154, 218))

         ## display text title
        x=self.x0+(self.width-self.txt_title.get_width())/2
        y=self.y0+5
        screen.blit(self.txt_title,(x,y))

        ## display text unit
        x=self.x0+self.width-self.txt_unit.get_width()
        y=self.y0+(self.font_title.get_height()+self.font_value.get_height()-self.font_unit.get_height())+5
        screen.blit(self.txt_unit,(x,y))

        pass

    def get_size(self):
        return self.width, self.height

    def set_float_precision(self, precision):
        self.precision=precision

    def draw(self,screen, pid):

        
        if pid['value']!='-':
            if pid['digits']==0:
                value=round(pid['value'])

                if "enum" in pid:
                    value=pid["enum"][pid["value"]]

            else:
                value=round(pid['value'],pid['digits'])


        else:
            value='-'
        
        

        if "enum" in pid:
            txt_value=self.font_enum.render(f'{value}', True, pygame.Color(255,255,255))
        else:     
            txt_value=self.font_value.render(f'{value}', True, pygame.Color(255,255,255))
        
        
        
        ## display text value
        x=self.x0+(self.width-txt_value.get_width()-self.txt_unit.get_width())
        y=self.y0+self.txt_title.get_height()+5
        screen.blit(txt_value,(x,y))

    
        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(screen, pygame.Color(255,0,255), self.rect, 1)
        
        
       