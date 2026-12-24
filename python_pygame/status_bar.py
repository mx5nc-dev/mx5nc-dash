import os
import sys
import time
import random
import math
import pygame
from pygame.locals import *
import vars

import widgets.button_rect as button_rect
import widgets.button_direction as button_direction

class dash:
    
    def __init__(self, screen):

        self.screen=screen
        
        self.button_rec=button_rect.Gauge(self.screen,("REC","PIDS"),0,0,(250,0,0))
        self.button_screenshot=button_rect.Gauge(self.screen,("SAVE","SCREEN"),0+10+150,0,(0,250,0))
        self.button_left=button_direction.Gauge(self.screen,"left",0+10+150+10+150,0,(0,100,200))
        self.button_right=button_direction.Gauge(self.screen,"right",0+10+150+10+150+10+150,0,(0,100,200))

        self.button_rec.draw((227,130,27))
        self.button_screenshot.draw((0,250,0))
        self.button_left.draw()
        self.button_right.draw()

        pygame.draw.rect(self.screen, pygame.Color(150,150,150), self.screen.get_rect(),2 )

        self.isready=False

    def update_ready_status(self, isready):

        if isready != self.isready:
            if isready==True:
                self.button_rec.draw((0,250,0))
            else:
                self.button_rec.draw((227,130,27))
            self.isready=isready


    def get_button(self,x,y):

        if self.button_rec.get_rect().collidepoint(x,y):
            return 1
        elif self.button_screenshot.get_rect().collidepoint(x,y):
            return 2
        elif self.button_left.get_rect().collidepoint(x,y):
            return 3
        elif self.button_right.get_rect().collidepoint(x,y):
            return 4


