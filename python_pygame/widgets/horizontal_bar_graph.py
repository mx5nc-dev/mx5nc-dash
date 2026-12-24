import os
import sys
import time
import random
import math

import pygame
import pygame.gfxdraw
from pygame.locals import *
import global_vars
hbg_height=80

class Gauge:
    def __init__(self, screen,title, pos,width,minmaxval):

        global height

        self.screen = screen
        self.x0= pos[0]
        self.y0= pos[1]
        self.width=width
        self.title=title
        self.font=pygame.font.SysFont('dejavusansmono', 25, bold=True)
        self.height=hbg_height;
        
  

        self.array=[0]*100
        
        self.maxvalue=minmaxval[1]
        self.minvalue=minmaxval[0]
        self.rangevalue=self.maxvalue-self.minvalue

        pass

    def get_height(self):
        return self.height

    def get_width(self):
        return self.width



    def draw(self, pid):

        txt_title=self.font.render(f'{self.title}', True, pygame.Color(255,255,255))
        

        if pid['value']!='-':
            if pid['digits']==0:
                value=round(pid['value'])
            else:
                value=round(pid['value'],pid['digits'])
            txt_value=self.font.render(f'{value:5}', True, pygame.Color(255,255,255))
        else:
            txt_value=self.font.render('-', True, pygame.Color(255,255,255))
            value=0
    

        self.array.insert(0,value)
        self.array=self.array[:-1]

        #print(self.array)
        
        ## display left text : title
        x=self.x0
        y=self.y0
        self.screen.blit(txt_title,(x,y))
        
        xg=x+110
        xw=self.width-(110)-76

        i=0
        for idx in self.array:
            
            xgw=(xw/len(self.array))

            xgxi=(self.x0+110+xw+5)-(1+i)*xgw

            

            
            yh=int((idx-self.minvalue)*self.height/self.rangevalue)
            y0=self.height-yh

            #print(f"{i} v={idx} xgxi={xgxi} xw={xw} xgw={xgw}  yh={yh} y0={y0}")

            fillcolor=pygame.Color(200,200,0)
            self.screen.fill(fillcolor,(xgxi,self.y0+y0,xgw-2,yh)) 

            i=i+1
       
        pygame.draw.rect(self.screen, pygame.Color(255,255,255), [xg, self.y0, xw , self.height], 1)

        x=self.x0+110+xw+10
        y=self.y0
        self.screen.blit(txt_value,(x,y))

        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(self.screen, pygame.Color(255,0,255), [self.x0, self.y0, self.width , self.height], 1)

            #pygame.draw.rect(self.screen, pygame.Color(255,150,255), [xg, self.y0, xw , self.height], 1)
        
        