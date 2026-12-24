import os
import sys
import time
import random
import math

import pygame
import pygame.gfxdraw
from pygame.locals import *
import global_vars
## scaled for 480*320
## 4 gauges per row
## 4 rows

class Gauge:
    
    def __init__(self,screen,title,x,y,c):
        self.screen = screen
        self.x=x
        self.y=y
        self.h=100
        self.w=150
        self.rgb=pygame.Color(c[0],c[1],c[2])
        self.title=title


        self.font = pygame.font.SysFont('dejavusansmono', 40, bold=True)
        self.font2 = pygame.font.SysFont('dejavusansmono', 32, bold=True)

        self.rect=pygame.Rect(self.x, self.y, self.w , self.h)

        pass



    def get_height(self):
        return self.h

    def get_width(self):
        return self.w

    def get_rect(self):
        return self.rect

    def draw(self,c=None):
        
        if c != None:
            self.rgb=pygame.Color(c[0],c[1],c[2])

        pygame.draw.rect(self.screen, self.rgb, self.rect)

        txt=self.font.render(f'{self.title[0]}', True, pygame.Color(255,255,255))
        self.screen.blit(txt,(self.x+5,self.y))

        txt=self.font.render(f'{self.title[1]}', True, pygame.Color(255,255,255))
        self.screen.blit(txt,(self.x+5,self.y+5+txt.get_height()))


        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(self.screen, pygame.Color(255,0,255), self.rect, 1)
        
        
       