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
    
    height=40
    
    def __init__(self, screen, pos,width, minwarnredmax):
        
        self.screen = screen
        self.x0= pos[0]
        self.y0= pos[1]
        self.width=width
        self.min=minwarnredmax[0]
        self.warnzone=minwarnredmax[1]
        self.redzone=minwarnredmax[2]
        self.max=minwarnredmax[3]
        
        pass

    def get_width(self):
        return self.width


    def draw(self, pid):
        
        if pid['value']!='-':
            if pid['digits']==0:
                value=round(pid['value'])
            else:
                value=round(pid['value'],pid['digits'])
        else:
            value=0

        ## Outer border
        xrect=self.x0
        yrect=self.y0
        wrect=self.width
        hrect=self.height
        
        fillcolor=pygame.Color(0,200,0)
        
        radius=round(self.height/2)
        ycenter= self.y0+radius;
        
        xcenter=round(self.x0+self.width/2)
        
        if value != "-":
        
            offset=0
            max_number_of_point=round((xcenter-self.x0)/(2*radius+offset));
            if value==0:
                number_of_point=0
            else:
                number_of_point=round(max_number_of_point*(value/self.max))
            
            #print(f"{value} {max_number_of_point} {number_of_point}")
            
            for rpminter in range(0,number_of_point+1):
                
                if(value<self.warnzone):
                    fillcolor=pygame.Color(0,200,0)
                elif(value<self.redzone):
                    fillcolor=pygame.Color(252,138,5)
                else:
                    fillcolor=pygame.Color(240,0,0) 
                
                
                
                xright=self.x0+self.width-radius-rpminter*(2*radius)
                pygame.draw.circle(self.screen,fillcolor,[xright,ycenter],radius,0)
                xleft=xrect+radius+rpminter*(2*radius)
                pygame.draw.circle(self.screen,fillcolor,[xleft,ycenter],radius,0)
        
        
        ## Outer border
        
        #print(f"w={wrect} h={hrect}")
        
        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(self.screen, pygame.Color(255,0,255), [self.x0, self.y0, self.width , self.height], 1)
        
       
        