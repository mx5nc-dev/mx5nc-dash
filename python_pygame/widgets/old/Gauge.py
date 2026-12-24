import os
import sys
import time
import random
import math


import pygame
import pygame.gfxdraw
from pygame.locals import *

class Gauge:
    def __init__(self, screen, font, pos, radius):
        print("Gauge init")
        self.screen = screen
        self.font = font
        self.pos_x= pos[0]
        self.pos_y=pos[1]
        self.radius = radius
        
        self.img=pygame.image.load(os.path.join(os.path.dirname(__file__),"speedo.png")).convert()
        self.img=pygame.transform.scale(self.img,(120,120))
        
        self.font2 =pygame.font.SysFont('dejavusansmono', 30, bold=True)
        
        pass
    
    def draw(self, angle):
        
        angle_start=(270-angle)
        angle_end=270
        
        
        pygame.draw.circle(self.screen,pygame.Color(200,0,0),(self.pos_x,self.pos_y),1,1)
        pygame.draw.circle(self.screen,pygame.Color(200,0,0),(self.pos_x,self.pos_y),self.radius,1)
        
        pygame.draw.rect(self.screen,pygame.Color(200,0,0),pygame.Rect(self.pos_x-self.radius, self.pos_y-self.radius,self.radius*2,self.radius*2),1)
        
        ## red zone
        pygame.draw.arc(self.screen, pygame.Color(200,0,0), [self.pos_x-self.radius, self.pos_y-self.radius,self.radius*2,self.radius*2], 0*math.pi/180,90*math.pi/180, int(self.radius/3))
        
        pygame.draw.arc(self.screen, pygame.Color(0,200,200), [self.pos_x-self.radius, self.pos_y-self.radius,self.radius*2,self.radius*2], angle_start*math.pi/180,angle_end*math.pi/180, int(self.radius/4))
        
        img1 = self.font.render(f'{angle}', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x-15,self.pos_y-15))
        
        #pygame.draw.arc(self.screen, pygame.Color(0,255,255), [self.pos_x-self.radius, self.pos_y-self.radius,self.radius*2,self.radius*2], 0*math.pi/180,(angle)*math.pi/180, 10)
         
        #pygame.gfxdraw.arc(self.screen, self.pos_x, self.pos_y+100,50, 0,0+angle, (200,150,200))
        #pygame.gfxdraw.pie(self.screen, self.pos_x-100, self.pos_y+100,50, 0,angle, (200,150,200))

    def draw2(self, angle):
        
        angle_start=(270-angle)-1
        angle_end=(270-angle)+1
        
        
        pygame.draw.circle(self.screen,pygame.Color(200,0,0),(self.pos_x,self.pos_y),1,1)
        pygame.draw.circle(self.screen,pygame.Color(200,0,0),(self.pos_x,self.pos_y),self.radius,1)
        
        pygame.draw.rect(self.screen,pygame.Color(200,0,0),pygame.Rect(self.pos_x-self.radius, self.pos_y-self.radius,self.radius*2,self.radius*2),1)
        
        ## red zone
        pygame.draw.arc(self.screen, pygame.Color(200,0,0), [self.pos_x-self.radius, self.pos_y-self.radius,self.radius*2,self.radius*2], 0*math.pi/180,90*math.pi/180, int(self.radius/3))
        
        pygame.draw.arc(self.screen, pygame.Color(0,200,200), [self.pos_x-self.radius, self.pos_y-self.radius,self.radius*2,self.radius*2], angle_start*math.pi/180,angle_end*math.pi/180, int(self.radius/4))
        
        img1 = self.font.render(f'{angle}', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x-15,self.pos_y-15))

    def drawArc(self,surface, x, y, radius, th, start, stop, color):
        points_outer = []
        points_inner = []
        n = int((abs(stop-start)/10))
        n= 20
        if n<2:
            n = 2
        for i in range(n):
            delta = i/(n-1)
            phi0 = (start + (stop-start)*delta)*math.pi/180
            x0 = round(x+radius*math.cos(phi0))
            y0 = round(y-radius*math.sin(phi0))
            points_outer.append([x0,y0])
            
            phi1 = (stop + (start-stop)*delta)*math.pi/180
            x1 = round(x+(radius-th)*math.cos(phi1))
            y1 = round(y-(radius-th)*math.sin(phi1))
            points_inner.append([x1,y1])
        points = points_outer + points_inner        
        pygame.gfxdraw.aapolygon(surface, points, color)
        pygame.gfxdraw.filled_polygon(surface, points, color)
        
        

    def drawArrow(self,surface, x0, y0, radius, th, angle, color):
        
        phi = angle*math.pi/180
        phi_b= (angle-6)*math.pi/180
        phi_c= (angle+6)*math.pi/180
        x=round(x0+radius*math.cos(phi))
        y=round(y0-radius*math.sin(phi))
        
        a=(x,y)            
        
        x=round(x0+(radius-radius*th/100)*math.cos(phi_b))
        y=round(y0-(radius-radius*th/100)*math.sin(phi_b))
        
        b=(x,y)
        
        x=round(x0+(radius-radius*th/100)*math.cos(phi_c))
        y=round(y0-(radius-radius*th/100)*math.sin(phi_c))
        c=(x,y)
            
        points = [a,b,c]        
        pygame.gfxdraw.aapolygon(surface, points, color)
        pygame.gfxdraw.filled_polygon(surface, points, color)

        

    def draw3(self, angle):
        
        angle_start=(270-angle)-5
        angle_end=(270-angle)+5
        
        val=int(angle*8000/255);
         #Load image

        self.screen.blit(self.img,(self.pos_x-self.radius,self.pos_y-self.radius))
        
        pygame.draw.circle(self.screen,pygame.Color(200,0,0),(self.pos_x,self.pos_y),1,1)
        pygame.draw.circle(self.screen,pygame.Color(200,0,0),(self.pos_x,self.pos_y),self.radius,1)
        
        pygame.draw.rect(self.screen,pygame.Color(200,0,0),pygame.Rect(self.pos_x-self.radius, self.pos_y-self.radius,self.radius*2,self.radius*2),1)
        
        ## red zone
        self.drawArc(self.screen,  self.pos_x, self.pos_y,self.radius,int(self.radius/3), 0,90, pygame.Color(200,0,0))
        ##self.drawArc(self.screen,  self.pos_x, self.pos_y,self.radius,int(self.radius/6), 0,360, pygame.Color(100,0,200))
        
        self.drawArrow(self.screen, self.pos_x, self.pos_y,self.radius,self.radius, 270-angle, pygame.Color(0,200,200))
        
        img1 = self.font2.render(f'{val}', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x-35,self.pos_y-15))
        
        
    def draw4(self, angle):
        
        angle_start=(270)
        angle_end=(270-angle)
        
        
        pygame.draw.circle(self.screen,pygame.Color(200,0,0),(self.pos_x,self.pos_y),1,1)
        pygame.draw.circle(self.screen,pygame.Color(200,0,0),(self.pos_x,self.pos_y),self.radius,1)
        
        pygame.draw.rect(self.screen,pygame.Color(200,0,0),pygame.Rect(self.pos_x-self.radius, self.pos_y-self.radius,self.radius*2,self.radius*2),1)
        
        ## red zone
        self.drawArc(self.screen,  self.pos_x, self.pos_y,self.radius,int(self.radius/3), 0,90, pygame.Color(200,0,0))
        ##self.drawArc(self.screen,  self.pos_x, self.pos_y,self.radius,int(self.radius/6), 0,360, pygame.Color(100,0,200))
        
        self.drawArc(self.screen, self.pos_x, self.pos_y,self.radius,int(self.radius/4), angle_start,angle_end, pygame.Color(0,200,200))

        img1 = self.font.render(f'{angle}', True, pygame.Color(255,255,255))
        self.screen.blit(img1,(self.pos_x-30,self.pos_y-15))        