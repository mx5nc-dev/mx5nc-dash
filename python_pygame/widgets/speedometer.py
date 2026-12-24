import os
import sys
import time
import random
import math

import global_vars
import pygame
import pygame.gfxdraw
from pygame.locals import *


class Gauge:
    def __init__(self, screen,title, pos):
        
        self.screen = screen
        self.x0=pos[0]
        self.y0=pos[1]
        self.radius = 275
        self.width=self.radius*2
        self.height=self.width
        


        self.rect=pygame.Rect(self.x0, self.y0, self.width , self.height)

        self.title=title
        
        #self.img=pygame.image.load(os.path.join(os.path.dirname(__file__),"speedo.png")).convert()
        #self.img=pygame.transform.scale(self.img,(120,120))
        
        self.font=pygame.font.SysFont('dejavusansmono', 45, bold=True)
        self.font2=pygame.font.SysFont('dejavusansmono', 40, bold=True)
        self.font3=pygame.font.SysFont('dejavusansmono', 30, bold=True)

        self.txt_value_empty=self.font.render('-', True, global_vars.cWhite)

        self.bg=pygame.Surface((self.width,self.height))
        self.bg.set_colorkey(pygame.Color(0, 0, 0))

 ## background 
        pygame.draw.circle(self.bg,pygame.Color(50, 50, 50),(self.radius,self.radius),self.radius-25,0)

        ## outer ring
        pygame.draw.circle(self.bg,pygame.Color(160, 160, 160),(self.radius,self.radius),self.radius,12)


        ## needle center
        pygame.draw.circle(self.bg,pygame.Color(20,20,20),(self.radius,self.radius),30,0)

        ## Arc comtpeur
        self.drawArc(self.bg,self.radius,self.radius,self.radius-27-25,6,0,270,pygame.Color(200,200,200))
        self.drawTxt(self.bg)


        #self.needle=pygame.Surface([240,6])
        #self.needle.set_colorkey((0,0,0))
        #pygame.draw.rect(self.needle,pygame.Color(200,0,0),pygame.Rect(0, 0, 240, 6)) 
        #self.needle.fill(pygame.Color(255,100,100))

        pass


    def get_height(self):
        return self.height

    def get_width(self):
        return self.width



    def drawRedZone(self,surface, x, y, radius, thick, start, stop, color):
        points_outer = []
        points_inner = []

        #print(f"{start} {stop}")

        n = int((abs(stop-start)/10))
        n= 40
        if n<2:
            n = 2
        for i in range(n):
            delta = i/(n-1)
            phi0 = math.radians(start + (stop-start)*delta)
            x0 = (x+radius*math.cos(phi0))
            y0 = (y-radius*math.sin(phi0))
            points_outer.append([x0,y0])
            
            phi1 = math.radians(stop + (start-stop)*delta)
            x1 = (x+(radius+thick)*math.cos(phi1))
            y1 = (y-(radius+thick)*math.sin(phi1))
            points_inner.append([x1,y1])
        points = points_outer + points_inner        
        
        pygame.gfxdraw.aapolygon(surface, points, color)
        pygame.gfxdraw.filled_polygon(surface, points, color)
        
       

    def drawArc(self,surface, x, y, radius, thick, start, stop, color):
        points_outer = []
        points_inner = []
        n = int((abs(stop-start)/10))
        n= 40
        if n<2:
            n = 2
        for i in range(n):
            delta = i/(n-1)
            phi0 = math.radians(start + (stop-start)*delta)
            x0 = (x+radius*math.cos(phi0))
            y0 = (y-radius*math.sin(phi0))
            points_outer.append([x0,y0])
            
            phi1 = math.radians(stop + (start-stop)*delta)
            x1 = (x+(radius-thick)*math.cos(phi1))
            y1 = (y-(radius-thick)*math.sin(phi1))
            points_inner.append([x1,y1])
        points = points_outer + points_inner        
        
        pygame.gfxdraw.aapolygon(surface, points, color)
        pygame.gfxdraw.filled_polygon(surface, points, color)
        
        n=16
        line_len=20
        for i in range(n+1):
            
            phi0 = math.radians(start + i*((stop-start)/n))
            phic = math.radians(0.7)

            p1=((x+(radius-line_len)*math.cos(phi0-phic)),(y-(radius-line_len)*math.sin(phi0-phic)))
            p2=((x+(radius+line_len)*math.cos(phi0-phic)),(y-(radius+line_len)*math.sin(phi0-phic)))
            p3=((x+(radius+line_len)*math.cos(phi0+phic)),(y-(radius+line_len)*math.sin(phi0+phic)))
            p4=((x+(radius-line_len)*math.cos(phi0+phic)),(y-(radius-line_len)*math.sin(phi0+phic)))


            pygame.gfxdraw.aapolygon(surface, (p1, p2, p3, p4), color)
            pygame.gfxdraw.filled_polygon(surface, (p1, p2, p3, p4), color)


        n=32
        line_len=10
        for i in range(n+1):
            phi0 = math.radians(start + i*((stop-start)/n))
            phic = math.radians(0.4)

            p1=((x+(radius)*math.cos(phi0-phic)),(y-(radius)*math.sin(phi0-phic)))
            p2=((x+(radius+line_len)*math.cos(phi0-phic)),(y-(radius+line_len)*math.sin(phi0-phic)))
            p3=((x+(radius+line_len)*math.cos(phi0+phic)),(y-(radius+line_len)*math.sin(phi0+phic)))
            p4=((x+(radius)*math.cos(phi0+phic)),(y-(radius)*math.sin(phi0+phic)))


            pygame.gfxdraw.aapolygon(surface, (p1, p2, p3, p4), color)
            pygame.gfxdraw.filled_polygon(surface, (p1, p2, p3, p4), color)

    def getTxtPos(self,surface, v):
        
        txt=self.font3.render(f'{v}', True, global_vars.cWhite)
        deg=self.vss2deg(v)
        if v<=130:
            offset=110-deg*0.05
        else:
            offset=110-deg*0.01
        phi = math.radians(deg)
        txt_h=txt.get_height()/2
        txt_w=txt.get_width()/2
        
        sign_y=-1
        sign_x=1
       
        x=(self.radius+sign_x*(self.radius-offset)*math.cos(phi))-txt_w
        y=(self.radius+sign_y*(self.radius-offset)*math.sin(phi))-txt_h

        surface.blit(txt,(x,y))
        




    def drawTxt(self,surface):
        self.getTxtPos(surface,10)
        self.getTxtPos(surface,30)
        self.getTxtPos(surface,50)
        self.getTxtPos(surface,70)
        self.getTxtPos(surface,80)
        self.getTxtPos(surface,90)
        self.getTxtPos(surface,110)
        self.getTxtPos(surface,130)
        self.getTxtPos(surface,150)
        self.getTxtPos(surface,170)
        self.getTxtPos(surface,190)
        self.getTxtPos(surface,210)

        txt=self.font2.render(f'VSS', True, pygame.Color(20,20,20))
        surface.blit(txt,(self.radius+30,self.radius+50))

        pygame.draw.rect(surface, pygame.Color(20,20,20), [self.radius+30,self.radius+90,150,50])



        

    def drawArrow(self,surface, x0, y0, angle, color):
        
        radius=250

        phi = math.radians(angle)
        phi_b= math.radians(angle-10)
        phi_c= math.radians(angle+10)


        x=round(x0+(radius)*math.cos(phi))
        y=round(y0-(radius)*math.sin(phi))
        
        a=(x,y)            
        
        x=round(x0+(-40)*math.cos(phi_b))
        y=round(y0-(-40)*math.sin(phi_b))
        
        b=(x,y)
        
        x=round(x0+(-40)*math.cos(phi_c))
        y=round(y0-(-40)*math.sin(phi_c))
        c=(x,y)
            
        points = [a,b,c]        
        pygame.gfxdraw.aapolygon(surface, points, color)
        pygame.gfxdraw.filled_polygon(surface, points, color)

        '''
        radius=250

        phi_a = math.radians(angle-1)
        phi_b = math.radians(angle+1)
        phi_c= math.radians(angle-8)
        phi_d= math.radians(angle+8)


        x=(x0+(radius-10)*math.cos(phi_a))
        y=(y0-(radius-10)*math.sin(phi_a))
        
        a=(x,y) 
        
        x=(x0+(radius-10)*math.cos(phi_b))
        y=(y0-(radius-10)*math.sin(phi_b))
        
        b=(x,y)            
        
        x=(x0+(-40)*math.cos(phi_c))
        y=(y0-(-40)*math.sin(phi_c))
        
        c=(x,y)
        
        x=(x0+(-40)*math.cos(phi_d))
        y=(y0-(-40)*math.sin(phi_d))
        d=(x,y)
            
        points = [a,b,c,d]        
        pygame.gfxdraw.aapolygon(surface, points, color)
        pygame.gfxdraw.filled_polygon(surface, points, color)
        '''
        '''
        radius=250

        phi = math.radians(angle)
        x=(x0+(-40)*math.cos(phi))
        y=(y0-(-40)*math.sin(phi))
        a=(x,y)
        x=(x0+(radius-10)*math.cos(phi))
        y=(y0-(radius-10)*math.sin(phi))
        b=(x,y)
        
        pygame.draw.line(surface, color,a,b,8)
        '''

    def vss2deg(self,vss):
        
        if vss <=10:
            graduation=0
            deg=270

        elif vss <=130:
            graduation=(270./16.)/10.

            
            deg=270-((vss-10)*graduation)
        else:
            graduation=(270./16.)/10.
            maxvalue=210-130
            deg=((210-vss)*(67.5))/maxvalue

        #print(f"{vss} {deg} {graduation}")

        return deg


        
    def draw(self, pid):

        if pid['value']!='-':
            if pid['digits']==0:
                value=round(pid['value'])
            else:
                value=round(pid['value'],pid['digits'])
            txt_value=self.font.render(f'{value:5}', True, global_vars.cWhite)
        else:
            txt_value=self.txt_value_empty
            value=0

        
        self.screen.blit(self.bg,(self.x0,self.y0))
        ## First draw background

       

        self.drawArrow(self.screen,self.x0+self.radius,self.y0+self.radius,self.vss2deg(value),pygame.Color(250,0,0))

       
        self.drawRedZone(self.screen,self.x0+self.radius,self.y0+self.radius,self.radius-65,10,self.vss2deg(value),self.vss2deg(0),pygame.Color(0,255,0))
       # blitRotate(self.screen, self.needle, (self.x0+self.radius,self.y0+self.radius), (0, 3), self.vss2deg(value))
       

        
        self.screen.blit(txt_value,(self.x0+self.radius+30,self.y0+self.radius+90))
      



        ## Finally, draw the widget border
        if(global_vars.draw_border==True):
            pygame.draw.rect(self.screen, pygame.Color(255,0,255), self.rect, 1)

def blitRotate2(surf, image, topleft, angle):

        rotated_image = pygame.transform.rotate(image, angle)
        new_rect = rotated_image.get_rect(center = image.get_rect(topleft = topleft).center)

        surf.blit(rotated_image, new_rect.topleft)
        pygame.draw.rect(surf, (255, 0, 0), new_rect, 2)

def blitRotate(surf, image, pos, originPos, angle):

    # offset from pivot to center
    image_rect = image.get_rect(topleft = (pos[0] - originPos[0], pos[1]-originPos[1]))
    offset_center_to_pivot = pygame.math.Vector2(pos) - image_rect.center
    
    # roatated offset from pivot to center
    rotated_offset = offset_center_to_pivot.rotate(-angle)

    # roatetd image center
    rotated_image_center = (pos[0] - rotated_offset.x, pos[1] - rotated_offset.y)

    # get a rotated image
    rotated_image = pygame.transform.rotate(image, angle)
    rotated_image_rect = rotated_image.get_rect(center = rotated_image_center)

    # rotate and blit the image
    surf.blit(rotated_image, rotated_image_rect)
  
    # draw rectangle around the image
    #pygame.draw.rect(surf, (255, 0, 0), (*rotated_image_rect.topleft, *rotated_image.get_size()),2)