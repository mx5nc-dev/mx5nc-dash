import os
import sys
import time
from datetime import datetime
import random
import math
import pygame
from pygame.locals import *
import vars
import gpsnav


class dash:
    
    def __init__(self,screen):
        self.draw_border=False
        self.f1 = pygame.font.SysFont('dejavusansmono', 18, bold=True)
        self.f2 = pygame.font.SysFont('dejavusansmono', 25, bold=True)
        self.screen=screen

        self.nb_rx_ps=0
        self.nb_tx_ps=0
        self.old_nb_rx=0
        self.old_nb_tx=0
        self.old_time=int(time.time()*1000)
        
    def display(self):



        currtime=int(time.time()*1000)
        delta=currtime-self.old_time

        nb_rx=vars.stats["nb_rx"]
        nb_tx=vars.stats["nb_tx"]

        if(delta>1000):

            self.nb_rx_ps=round(1000*(nb_rx-self.old_nb_rx)/(delta),1)
            self.nb_tx_ps=round(1000*(nb_tx-self.old_nb_tx)/(delta),1)

            self.old_nb_rx=vars.stats["nb_rx"]
            self.old_nb_tx=vars.stats["nb_tx"]
            self.old_time=currtime

        str=f'TX={nb_tx} {self.nb_tx_ps} /s'
        t = self.f1.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,10))

        str=f'RX={nb_rx} {self.nb_rx_ps} /s'
        t = self.f1.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,30))

        str=f'rate={vars.rate:.4f}'
        t = self.f1.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,50))


        str=f'PIDS={len(vars.PIDS)} MODE22={len(vars.MODE22)}'
        t = self.f1.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,70))


        str=f"Mode:{gpsnav.gpsvalue['mode']} Speed: {gpsnav.gpsvalue['speed']} km/h"
        t = self.f2.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,100))  

        str=f"Lat:{gpsnav.gpsvalue['lat']}"
        t = self.f2.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,135))  

        str=f"Lon:{gpsnav.gpsvalue['lon']}"
        t = self.f2.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,170))  


        str=f"Alt:{gpsnav.gpsvalue['altMSL']}"
        t = self.f2.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,205))  
        

        #str=f"Alt:{gpsnav.gpsvalue['alt']}"
        #t = self.f.render(str, True, pygame.Color("white"))
        #self.screen.blit(t,(20,230))  
        str=f"PI : {datetime.now().isoformat()}"
        t = self.f1.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,260))  


        str=f"GPS: {gpsnav.gpsvalue['time']}"
        t = self.f1.render(str, True, pygame.Color("white"))
        self.screen.blit(t,(20,280))  


    def set_draw_border(self, draw_border):
        self.draw_border=draw_border