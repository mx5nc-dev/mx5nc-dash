import os
import sys
import time
import random
import math


import pygame
import pygame.gfxdraw
from pygame.locals import *

class Gauge:
    def __init__(self, screen, font, pos):
        print("Gauge init")
        self.screen = screen
        self.font = font
        self.pos_x= pos[0]
        self.pos_y= pos[1]
        self.height=40
        self.width=600
        self.maxrich=0.7
        self.maxlean=1.3

        pass
    
    def draw(self, λ):
        
        if 0.9<=λ<=1.1: #Normal
            c=pygame.Color(0,200,0)
        elif λ<0.9: #Rich
            c=pygame.Color(200,0,0)
        elif λ>1.1: #Lean
            c=pygame.Color(0,0,200)
        
        xlambda=self.pos_x+self.width-(1-self.maxrich)*self.width/(self.maxlean-self.maxrich)
         
        
        xl=self.pos_x+self.width-(λ-self.maxrich)*self.width/(self.maxlean-self.maxrich)
        if(xl<self.pos_x):
            xl=self.pos_x
        if(xl>self.pos_x+self.width):
            xl=self.pos_x+self.width
            
        if xl>xlambda:
            self.screen.fill(c,(self.pos_x+self.width/2,self.pos_y, xl-xlambda,self.height))   
        else:
            self.screen.fill(c,(xl,self.pos_y,xlambda-xl,self.height))   
        
            
        pygame.draw.line(self.screen, pygame.Color(255,255,255), (xl,self.pos_y-1), (xl,self.pos_y + self.height+1 ), 1)

        pygame.draw.rect(self.screen, pygame.Color(255,255,255), [self.pos_x, self.pos_y, self.width , self.height], 1)
        pygame.draw.line(self.screen, pygame.Color(255,255,255), (self.pos_x+self.width/2, self.pos_y-1), (self.pos_x+self.width/2 , self.pos_y+1), 1)
        
        font =pygame.font.SysFont('dejavusansmono', 40, bold=True)
        img1 = font.render(f'λ={λ:.2f}', True, c)
        self.screen.blit(img1,(self.pos_x+self.width/2-60,self.pos_y+self.height))
        
        img1 = self.font.render('lean', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x,self.pos_y+self.height+10))
        
       
        
        img1 = self.font.render('rich', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x+self.width-30,self.pos_y+self.height+10))
        
              
        
        #pygame.draw.rect(self.screen, pygame.Color(200,200,60), [self.pos_x, self.pos_y, 30 , int(red/2)], 2)

       