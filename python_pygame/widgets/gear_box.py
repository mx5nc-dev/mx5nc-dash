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
    
    def __init__(self, screen,pid, pos,w=None,h=None):
        self.screen = screen
        self.x0= pos[0]
        self.y0= pos[1]
        self.pid=pid

        self.font_value=pygame.font.SysFont('dejavusansmono', 50, bold=True)  ## Value

        if w != None:
            self.width=w
        else:
            self.width=100

        if h != None:
            self.height=h
        else:
            self.height=180

        self.rect=pygame.Rect(self.x0, self.y0, self.width , self.height)
        


        pass

    def get_size(self):
        return self.width, self.height

    def set_float_precision(self, precision):
        self.precision=precision

    def draw(self):

        
        if self.pid['value']!='-':
            if self.pid['digits']==0:
                value=round(self.pid['value'])

                if "enum" in self.pid:
                    value=self.pid["enum"][self.pid["value"]]

            else:
                value=round(self.pid['value'],self.pid['digits'])


        else:
            value='-'
        
        txt_value=self.font_value.render(f'{value}', True, pygame.Color(255,255,255),pygame.Color(1,1,1))
        
        
        
        ## display text value
        x=self.x0+(self.width-txt_value.get_width())/2
        y=self.y0+(self.height-txt_value.get_height())/2
        self.screen.blit(txt_value,(x,y))

    

        pygame.draw.rect(self.screen, pygame.Color(255,0,0), self.rect, 8)
        
        
       