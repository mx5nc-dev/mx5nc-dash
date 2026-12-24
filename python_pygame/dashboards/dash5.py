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
import widgets.horizontal_gear_alert as gear_alert
import widgets.horizontal_bar_graph as hbargraph

class dash:
    
    def __init__(self,screen):
        
        self.screen=screen
        x=0
        y=0
        self.gear_h_top=gear_alert.Gauge(screen,[x,y],480,[0,5800,6500,7200])
        
        #x=10
        #y=50
        #self.RPM_hgauge = widgets.horizontal_gauge.Gauge(screen,' RPM',  [x,y],439,[0,5800,6500,7200] )
        
        x=10
        y=100
        self.hbar=widgets.horizontal_bar_graph.Gauge(screen,'KNOCKR', [x,y],450, [0,8])


        
        x=10
        y=145
        self.lambda_h_d_gauge=widgets.horizontal_gauge_delta.Gauge(screen,'   λ','', [x,y],470, [0.7,0.8,1,1.1,1.3])
        
        



        #x=0
        #y=160
        #self.MAF_hgauge = horizontal.Gauge(screen,' MAF', [x,y],480,[0,200,200,200] )
        

        x=10
        y=190
        self.stft_h_d_gauge=widgets.horizontal_gauge_delta.Gauge(screen,'STFT','%', [x,y],470, [-20,-10,0,10,20])
        
        x=10
        y=235
        self.ltft_h_d_gauge=widgets.horizontal_gauge_delta.Gauge(screen,'LTFT','%', [x,y],470, [-20,-10,0,10,20])
        
        x=0
        y=screen.get_height()-gear_alert.Gauge.height
        self.gear_h_bottom=gear_alert.Gauge(screen,[x,y],480,[0,5800,6500,7200])
        
        self.f1 = pygame.font.SysFont('dejavusansmono', 28, bold=True)
        self.f2 = pygame.font.SysFont('dejavusansmono', 23, bold=True)
        
    def display(self):
        self.lambda_h_d_gauge.draw(vars.PID_EQ_RAT11)
        self.gear_h_top.draw(vars.PID_RPM)
        self.gear_h_bottom.draw(vars.PID_RPM)
        #self.RPM_hgauge.draw(vars.rpm)
        
        #self.MAF_hgauge.draw(vars.maf)
        
        self.stft_h_d_gauge.draw(vars.PID_STFT)
        self.ltft_h_d_gauge.draw(vars.PID_LTFT)

        self.hbar.draw(vars.MODE22_KNOCKR)

        str=f'O2 LOOP : {vars.PID_FUELSYS["enum"][vars.PID_FUELSYS["value"]]}'
        t = self.f1.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(int((self.screen.get_width()-t.get_width())/2),50))
