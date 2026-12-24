import os
import sys
import time
import random
import math
import pygame
from pygame.locals import *
import vars

import widgets.speedometer as speedometer
import widgets.rpmmeter as rpmmeter
import widgets.vertical_gauge_delta as vertical_gauge_delta
import widgets.txt_block as text
import widgets.gear_box as gear_box


class dash:
    
    def __init__(self,screen):
        
        self.bg=pygame.Surface(screen.get_size());
        self.screen=screen

        self.RPM=rpmmeter.Gauge(self.bg, 'RPM',(5,50) )
        self.VSS=speedometer.Gauge(self.bg, 'VSS',(725,50) )
        
        self.lambda_h_d_gauge=vertical_gauge_delta.Gauge(self.screen,vars.PID_EQ_RAT11, [580,190],400, [0.70,0.8,1,1.1,1.3])
        self.total_trims=vertical_gauge_delta.Gauge(self.screen,vars.PID_FT, [650,190],400, [-20,-10,0,10,20])
        
        self.gearbox=gear_box.Gauge(screen,vars.PID_GEAR,(255,187),50,60)

        self.d13=text.Gauge(self.bg, 'MAF','g/s', [500,60],150)
        self.d31=text.Gauge(self.bg, 'ECT','°C', [625,60],150)
        
        
    def display(self):
        
        ## Blit the background
        self.screen.blit(self.bg, (0,0));

        self.RPM.draw(vars.PID_RPM)
        self.VSS.draw(vars.PID_VSS)
        self.lambda_h_d_gauge.draw()
       
        self.total_trims.draw()

        self.d31.draw(self.screen,vars.PID_ECT)
        self.d13.draw(self.screen,vars.PID_MAF)

        self.gearbox.draw()


  

        