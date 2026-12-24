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
    def __init__(self, screen,title, unit, pos, width, minrefmax):
        self.screen = screen
        self.font = pygame.font.SysFont('dejavusansmono', 30, bold=True)
        self.x0= pos[0]
        self.y0= pos[1]
        self.height=35;
        self.width=width
        self.title=title
        self.unit=unit
        self.min=minrefmax[0]
        self.minwarn=minrefmax[1]
        self.refval=minrefmax[2]
        self.maxwarn=minrefmax[3]
        self.max=minrefmax[4]
        
        pass

    def get_height(self):
        return self.height

    def get_width(self):
        return self.width



    def draw(self, pid):
        
        

        if pid['value'] == "-":
            txt_value=self.font.render('-', True, pygame.Color(255,255,255))
            value=self.refval
        else:
            if pid['digits']==0:
                value=round(pid['value'])
            else:
                value=round(pid['value'],pid['digits'])
            txt_value=self.font.render(f'{value}', True, pygame.Color(255,255,255))
        
        txt_title=self.font.render(f'{self.title}', True, pygame.Color(255,255,255))
        
        
        ## display left text : title
        x=self.x0
        y=self.y0
        self.screen.blit(txt_title,(x,y))
        
        ## Outer border
        xrect=self.x0+90
        yrect=self.y0
        wrect=self.width-(90)-110
        hrect=self.height
        #print(f"w={wrect} h={hrect}")
        pygame.draw.rect(self.screen, pygame.Color(255,255,255), [xrect, yrect, wrect , hrect], 1)
        
        
        xref=xrect+wrect/2
        xval=xrect+(value-self.min)*wrect/(self.max-self.min)
        
        xminwarn=xrect+(self.minwarn-self.min)*wrect/(self.max-self.min)
        xmaxwarn=xrect+(self.maxwarn-self.min)*wrect/(self.max-self.min)
        
        if(xval<xrect):
            xval=xrect
        if(xval>xrect+wrect):
            xval=xrect+wrect
        
        
        if xval>xref:
            
            if(xval<=xmaxwarn):
                fillcolor=pygame.Color(0,200,0)
                self.screen.fill(fillcolor,(xref,yrect, xval-xref,hrect))
            if(xval>xmaxwarn):
                fillcolor=pygame.Color(0,200,0)
                self.screen.fill(fillcolor,(xref,yrect, xmaxwarn-xref,hrect))
                fillcolor=pygame.Color(252,138,5)
                self.screen.fill(fillcolor,(xmaxwarn,yrect, xval-xmaxwarn,hrect))
        else:
            
            if(xval>=xminwarn):
                fillcolor=pygame.Color(0,200,0)
                self.screen.fill(fillcolor,(xval,yrect,xref-xval,hrect))
            if(xval<xminwarn):
                fillcolor=pygame.Color(252,138,5)
                self.screen.fill(fillcolor,(xval,yrect,xminwarn-xval,hrect))
                fillcolor=pygame.Color(0,200,0)
                self.screen.fill(fillcolor,(xminwarn,yrect,xref-xminwarn,hrect))
        
        ## Draw floating bar    
        pygame.draw.line(self.screen, pygame.Color(255,0,0), (xval,self.y0), (xval,self.y0 + self.height ), 1)
        
        ## Draw middle ref line
        pygame.draw.line(self.screen, pygame.Color(0,0,255), (xref,self.y0), (xref,self.y0 + self.height ), 1)
        
        
        ## display right text : value
        x=xrect+wrect+5
        y=self.y0
        self.screen.blit(txt_value,(x,y))
            
              
        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(self.screen, pygame.Color(255,0,255), [self.x0, self.y0, self.width , self.height], 1)
     