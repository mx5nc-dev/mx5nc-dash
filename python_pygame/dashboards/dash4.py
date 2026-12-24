import os
import sys
import time
import random
import math
import pygame
from pygame.locals import *
import vars

import widgets.horizontal_bar_graph as hbargraph

class dash:
    
    def __init__(self,screen):
        
        self.screen=screen
        
        
        #x=10
        #y=50
        #self.RPM_hgauge = widgets.horizontal_gauge.Gauge(screen,' RPM',  [x,y],439,[0,5800,6500,7200] )
        
        x=5
        y=10
        self.row1=hbargraph.Gauge(screen,'    TP', [x,y],screen.get_width()-50, [0,100])

        y=y+hbargraph.hbg_height+10

        self.row2=hbargraph.Gauge(screen,'  LOAD', [x,y],screen.get_width()-50, [0,100])
        y=y+hbargraph.hbg_height+10
        self.row3=hbargraph.Gauge(screen,'DUTYPW', [x,y],screen.get_width()-50, [0,100])
        y=y+hbargraph.hbg_height+10
        self.row4=hbargraph.Gauge(screen,'   MAF', [x,y],screen.get_width()-50, [0,160])
        y=y+hbargraph.hbg_height+10
        self.row5=hbargraph.Gauge(screen,'  VBAT', [x,y],screen.get_width()-50, [13,14.5])
               
        
    def display(self):
        
        self.row1.draw(vars.PID_TP)
        self.row2.draw(vars.PID_LOAD_ABS)
        self.row3.draw(vars.PID_INJDUTYCYCLE)
        self.row4.draw(vars.PID_MAF)
        self.row5.draw(vars.PID_VPWR)

        
