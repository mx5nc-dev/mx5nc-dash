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
        self.height=128
        self.width=30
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
        
        ylambda=self.pos_y+self.height-(1-self.maxrich)*self.height/(self.maxlean-self.maxrich)
         
        
        yl=self.pos_y+self.height-(λ-self.maxrich)*self.height/(self.maxlean-self.maxrich)
        if(yl<self.pos_y):
            yl=self.pos_y
        if(yl>self.pos_y+self.height):
            yl=self.pos_y+self.height
            
        if yl>ylambda:
            self.screen.fill(c,(self.pos_x,self.pos_y+self.height/2,self.width,yl-ylambda))   
        else:
            self.screen.fill(c,(self.pos_x,yl,self.width,ylambda-yl))   
        
            
        pygame.draw.line(self.screen, pygame.Color(255,255,255), (self.pos_x-1, yl), (self.pos_x + self.width+1 , yl), 1)

        pygame.draw.rect(self.screen, pygame.Color(255,255,255), [self.pos_x, self.pos_y, self.width , self.height], 1)
        pygame.draw.line(self.screen, pygame.Color(255,255,255), (self.pos_x-1, self.pos_y+self.height/2), (self.pos_x + self.width+1 , self.pos_y+self.height/2), 1)
        img1 = self.font.render('λ=1', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x+self.width+10,self.pos_y+self.height/2-10))
        
        img1 = self.font.render('lean', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x+self.width+10,self.pos_y-10))
        
        img1 = self.font.render('rich', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x+self.width+10,self.pos_y+self.height-10))
        
        
        img1 = self.font.render(f'λ={λ:.2f}', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x,self.pos_y+self.height+10))
        
        #pygame.draw.rect(self.screen, pygame.Color(200,200,60), [self.pos_x, self.pos_y, 30 , int(red/2)], 2)

       