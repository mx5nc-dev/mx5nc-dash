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
    def __init__(self, screen,pid, pos,height, minrefmax):
        self.screen = screen
        self.x0= pos[0]
        self.y0= pos[1]
        self.height=height
        self.min=minrefmax[0]
        self.minwarn=minrefmax[1]
        self.refval=minrefmax[2]
        self.maxwarn=minrefmax[3]
        self.max=minrefmax[4]
        self.pid=pid
        self.title=self.pid["name"]
        self.font=pygame.font.SysFont('dejavusansmono', 20, bold=True)
        self.width=50;
 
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
        xrect=self.x0
        yrect=self.y0+txt_value.get_height()+txt_title.get_height()
        wrect=self.width
        hrect=self.height-(txt_value.get_height()+txt_title.get_height())
        #print(f"w={wrect} h={hrect}")
        pygame.draw.rect(self.screen, pygame.Color(255,0,255), [xrect, yrect, wrect , hrect], 1)
        
        yref=yrect+hrect-(self.refval-self.min)*hrect/(self.max-self.min)
        yval=yrect+hrect-(value-self.min)*hrect/(self.max-self.min)
        
        yminwarn=yrect+hrect-(self.minwarn-self.min)*hrect/(self.max-self.min)
        ymaxwarn=yrect+hrect-(self.maxwarn-self.min)*hrect/(self.max-self.min)
      

        if(yval<yrect):
            yval=yrect
        if(yval>yrect+hrect):
            yval=yrect+hrect

        #print(f"yval={yval} yref={yref} yref0={yref0} yminwarn={yminwarn} ymaxwarn={ymaxwarn}")


        if yval>yref:
            
            if(yval<yminwarn):
                fillcolor=pygame.Color(0,200,0)
                self.screen.fill(fillcolor,(xrect,yref, wrect,yval-yref))
            if(yval>=yminwarn):
                fillcolor=pygame.Color(0,200,0)
                self.screen.fill(fillcolor,(xrect,yref, wrect,yminwarn-yref))
                fillcolor=pygame.Color(252,138,5)
                self.screen.fill(fillcolor,(xrect,yminwarn, wrect,yval-yminwarn))
        else:
            
            if(yval>ymaxwarn):
                fillcolor=pygame.Color(0,200,0)
                self.screen.fill(fillcolor,(xrect,yval, wrect,yref-yval))
            if(yval<=ymaxwarn):
                fillcolor=pygame.Color(0,200,0)
                self.screen.fill(fillcolor,(xrect,ymaxwarn, wrect,yref-ymaxwarn))

                fillcolor=pygame.Color(252,138,5)
                self.screen.fill(fillcolor,(xrect,yval, wrect,ymaxwarn-yval))



        ## Draw middle ref
        pygame.draw.line(self.screen, pygame.Color(255,255,255), (self.x0,yref), (self.x0+wrect,yref), 2)
        
        ## Draw middle ref
        pygame.draw.line(self.screen, pygame.Color(0,0,255), (self.x0,yval), (self.x0+wrect,yval), 2)
      
        #pygame.draw.line(self.screen, pygame.Color(252,138,5), (self.x0,yminwarn), (self.x0+wrect,yminwarn), 2)
        #pygame.draw.line(self.screen, pygame.Color(138,252,5), (self.x0,ymaxwarn), (self.x0+wrect,ymaxwarn), 2)


       
            
        
        ## Finally, draw the outer border
        pygame.draw.rect(self.screen, pygame.Color(255,255,255), [xrect, yrect, wrect , hrect], 1)
       
        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(self.screen, pygame.Color(255,0,255), [self.x0, self.y0, self.width , self.height], 1)