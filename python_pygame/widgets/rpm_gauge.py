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
    def __init__(self, screen,title, pos,width, minwarnredmax):
        self.screen = screen
        self.x0= pos[0]
        self.y0= pos[1]
        self.width=width
        self.height=160

        self.rect=pygame.Rect(self.x0, self.y0, self.width , self.height)

        self.min=minwarnredmax[0]
        self.warnzone=minwarnredmax[1]
        self.redzone=minwarnredmax[2]
        self.max=minwarnredmax[3]
        self.title=title
        self.font=pygame.font.SysFont('dejavusansmono', 55, bold=True)
        self.font_small=pygame.font.SysFont('dejavusansmono', 30, bold=True)


        pass

    def get_height(self):
        return self.height

    def get_width(self):
        return self.width


    def draw(self, pid):

        if pid['value']!='-':
            if pid['digits']==0:
                value=round(pid['value'])
            else:
                value=round(pid['value'],pid['digits'])
            txt_value=self.font.render(f'{value:5}', True, pygame.Color(255,255,255))
        else:
            txt_value=self.font.render('-', True, pygame.Color(255,255,255))
            value=0



        txt_title=self.font_small.render(f'{self.title}', True, pygame.Color(255,255,255))
        
        

        ## Outer border
        xrect=self.x0
        yrect=self.y0
        wrect=self.width-(xrect)
        hrect=self.height
        #print(f"w={wrect} h={hrect}")
        #pygame.draw.rect(self.screen, pygame.Color(255,255,255), [xrect, yrect, wrect , hrect], 1)
        
        ## Fill
        
        ## first calculate the value coordinate
        xval=xrect+(value-self.min)*wrect/(self.max-self.min)
        
        ##Then make sure values are bounded
        if(xval<xrect):
            xval=xrect
        if(xval>xrect+wrect):
            xval=xrect+wrect
        
        ## then calculate the redzone coordinate
        xred=xrect+(self.redzone)*wrect/(self.max)
        xwarn=xrect+(self.warnzone)*wrect/(self.max)
        if xval <= xwarn:
            fillcolor=pygame.Color(0,200,0)
            self.screen.fill(fillcolor,(xrect,yrect,xval-xrect,hrect)) 

        if xval > xwarn and xval <= xred:
            
            fillcolor=pygame.Color(0,200,0)
            self.screen.fill(fillcolor,(xrect,yrect,xwarn-xrect,hrect))
            fillcolor=pygame.Color(252,138,5)
            self.screen.fill(fillcolor,(xwarn,yrect,xval-xwarn,hrect)) 
        ## if xvalin red zone, redraw with red color
        if xval > xred:
            
            fillcolor=pygame.Color(0,200,0)
            self.screen.fill(fillcolor,(xrect,yrect,xwarn-xrect,hrect))
            fillcolor=pygame.Color(252,138,5)
            self.screen.fill(fillcolor,(xwarn,yrect,xred-xwarn,hrect))
            fillcolor=pygame.Color(200,0,0)
            self.screen.fill(fillcolor,(xred,yrect,xval-xred,hrect)) 
                
        
        ## Draw outer rect
        ##pygame.draw.rect(self.screen, pygame.Color(255,255,255), [xrect, yrect, wrect , hrect], 1)


        ## Now add mask triangles

        p1=(xrect,yrect)
        p2=(xrect+200,yrect)
        p3=(xrect,yrect+(hrect/1.6))
        
        points=(p1,p2,p3)
        pygame.draw.polygon(self.screen, pygame.Color(0,0,0), points)
        
        p1=(xrect,yrect+hrect)
        p2=(xrect+200,yrect+(hrect/1.6))
        p3=(xrect+wrect,yrect+(hrect/1.6))
        p4=(xrect+wrect,yrect+hrect)
        
        points=(p1,p2,p3,p4)
        pygame.draw.polygon(self.screen, pygame.Color(0,0,0), points)
        
        
        ## Black separator
        for i in range(1,40):
            x=xrect+i*(wrect/40)
            
            pygame.draw.line(self.screen, pygame.Color(0,0,0), (x,self.y0), (x,self.y0 + self.height ), 4)

        #self.screen.blit(txt_title,(self.x0+220,self.y0+125))
        #self.screen.blit(txt_value,(self.x0+270,self.y0+100))

            
        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(self.screen, pygame.Color(255,0,255), self.rect, 1)
        
        