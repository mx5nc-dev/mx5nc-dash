import os
import sys
import time
import random
import math
import pygame
from pygame.locals import *
import vars

import widgets.horizontal_gauge as horizontal
import widgets.horizontal_gauge_delta
import widgets.txt_block
import widgets.horizontal_gear_alert
import widgets.vertical_gauge as vertical
import widgets.vertical_gauge_delta as vertical_gauge_delta

class dash:
    
    def __init__(self,screen):
       
        x=20
        y=50
        offset=100
        h=screen.get_height()-120-y
        
        self.b=[None]*12
        print(self.b)
        
        index=0;self.b[index]=vertical.Gauge(screen, vars.PID_VSS,[x+index*offset,y],h,[0,90,130,200] )
        index=index+1;self.b[index]=vertical.Gauge(screen, vars.PID_RPM,[x+index*offset,y],h,[0,5800,6500,7200] )
        index=index+1;self.b[index]=vertical.Gauge(screen, vars.PID_TP,[x+index*offset,y],h,[0,80,90,100] )
        index=index+1;self.b[index]=vertical.Gauge(screen, vars.PID_MAP,[x+index*offset,y],h,[0,80,95,100] )
        index=index+1;self.b[index]=vertical.Gauge(screen, vars.PID_MAF,[x+index*offset,y],h,[0,80,90,160] )    
        index=index+1;self.b[index]=vertical.Gauge(screen, vars.PID_INJDUTYCYCLE,[x+index*offset,y],h,[0,80,90,100] )   

        x=x+60
        index=index+1;self.b[index]=vertical.Gauge(screen, vars.PID_SPARKADV,[x+(index)*offset,y],h,[0,10,20,30] ) 
        index=index+1;self.b[index]=vertical.Gauge(screen, vars.MODE22_VT_ACT,[x+(index)*offset,y],h,[0,10,20,30] )     

        x=x+20
        index=index+1;self.b[index]=vertical_gauge_delta.Gauge(screen,vars.PID_EQ_RAT11, [x+(index+1)*offset,y],h, [0.70,0.8,1,1.1,1.3])
        index=index+1;self.b[index]=vertical_gauge_delta.Gauge(screen,vars.PID_FT, [x+(index+1)*offset,y],h, [-20,-10,0,10,20])

        index=index+1;self.b[index]=vertical.Gauge(screen, vars.PID_ECT,[x+(index+1)*offset,y],h,[0,100,110,120] )
        
        
    def display(self):
        
        for i in range(len(self.b)):
            if self.b[i] is not None:
                self.b[i].draw()
        
