import os
import sys
import time
import random
import math
import global_vars
import pygame
import pygame.gfxdraw
from pygame.locals import *

class Gauge:
    def __init__(self, screen,pid, pos,height, minwarnredmax):
        self.screen = screen
        self.x0= pos[0]
        self.y0= pos[1]
        self.height=height
        self.min=minwarnredmax[0]
        self.warnzone=minwarnredmax[1]
        self.redzone=minwarnredmax[2]
        self.max=minwarnredmax[3]
        self.pid=pid
        self.title=self.pid['name']
        self.font=pygame.font.SysFont('dejavusansmono', 30, bold=True)
        self.width=70;
 
        pass

    def get_height(self):
        return self.height

    def get_width(self):
        return self.width



    def draw(self):
        
        

        if self.pid['value'] == "-":
            txt_value=self.font.render('-', True, pygame.Color(255,255,255))
            value=0
        else:
            if self.pid['digits']==0:
                value=round(self.pid['value'])
            else:
                value=round(self.pid['value'],self.pid['digits'])
            txt_value=self.font.render(f'{round(value,2):4}', True, pygame.Color(255,255,255))
        
        txt_title=self.font.render(f'{self.title:4}', True, pygame.Color(63, 154, 218))
        
        
        ## display top text : title
        x=self.x0
        y=self.y0
        self.screen.blit(txt_title,(x,y))
        
        #print(f"y={y} + h={txt_title.get_height()}")
        
        ## display text : value
        x=x
        y=y+txt_title.get_height()
        self.screen.blit(txt_value,(x,y))
        
        #print(f"y={y} + h={txt_title.get_height()}")
        ## Outer border
        xrect=x+5
        yrect=y+txt_value.get_height()
        wrect=self.width-10
        hrect=self.height-(txt_value.get_height()+txt_title.get_height())
        #print(f"w={wrect} h={hrect}")
        pygame.draw.rect(self.screen, pygame.Color(255,255,255), [xrect, yrect, wrect , hrect], 1)
        
        ## Fill
        
        ## first calculate the value coordinate
        hval=(value-self.min)*hrect/(self.max-self.min)
        
        ##Then make sure values are bounded
        if(hval<0):
            hval=0
        if(hval>hrect):
            hval=hrect
        
        ## then calculate the redzone coordinate
        hred=(self.redzone)*hrect/(self.max)
        hwarn=(self.warnzone)*hrect/(self.max)
        
        
        
        if hval < hwarn:
            fillcolor=pygame.Color(0,200,0)
            self.screen.fill(fillcolor,(xrect,yrect+(hrect-hval),wrect,hval)) 

            

        elif hval < hred :
            
            fillcolor=pygame.Color(0,200,0)
            self.screen.fill(fillcolor,(xrect,yrect+(hrect-hwarn),wrect,hwarn))
            fillcolor=pygame.Color(252,138,5)
            self.screen.fill(fillcolor,(xrect,yrect+(hrect-hval),wrect,hval-hwarn))
            
            
        ## if yvalin red zone, redraw with red color
        else:
            
            fillcolor=pygame.Color(0,200,0)
            self.screen.fill(fillcolor,(xrect,yrect+(hrect-hwarn),wrect,hwarn)) 
            fillcolor=pygame.Color(252,138,5)
            self.screen.fill(fillcolor,(xrect,yrect+(hrect-hred),wrect,hred-hwarn))
            fillcolor=pygame.Color(200,0,0)
            self.screen.fill(fillcolor,(xrect,yrect+(hrect-hval),wrect,hval-hred))
            
            
        
        ## Finally, draw the outer border
        pygame.draw.rect(self.screen, pygame.Color(255,255,255), [xrect, yrect, wrect , hrect], 1)
        
            
                
       
        
        
        
        ## Black separator
        for i in range(1,20):
            y=yrect+i*(hrect/20)
            
            pygame.draw.line(self.screen, pygame.Color(0,0,0), (xrect+2,y), (xrect+self.width-10-2,y), 2)
        
        
        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(self.screen, pygame.Color(255,0,255), [self.x0, self.y0, self.width , self.height], 1)