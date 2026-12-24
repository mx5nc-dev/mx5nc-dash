import os
import sys
import time
import random
import math
import pygame
from pygame.locals import *
import vars

import widgets.txt_block as text
import widgets.gear_box as gear_box
import widgets.rpm_gauge as rpm_gauge


class dash:
    
    def __init__(self, screen):
        
        self.screen=screen
        
        self.rpm=rpm_gauge.Gauge(screen,"RPM",(0,15),screen.get_width(),[0,5500,6200,7600])
        self.gearbox=gear_box.Gauge(screen,vars.PID_GEAR,(621,151),68,90)

        ## Surface that will save the background
        self.bg=pygame.Surface(screen.get_size());
        
        
        offset=180
        
        ## TEXTs
        x=0
        
        ## Row 1
        y=220
        self.d11=text.Gauge(self.bg, 'RPM','', [x+0*offset,y])
        self.d12=text.Gauge(self.bg, 'VSS','km/h', [x+1*offset,y])
        self.d13=text.Gauge(self.bg, 'MAP','kPa', [x+2*offset,y])
        self.d14=text.Gauge(self.bg, '','', [x-50+3*offset,y-100])
        self.d15=text.Gauge(self.bg, 'MAF','g/s', [x+4*offset,y])
        self.d16=text.Gauge(self.bg, 'Lambda','λ', [x+5*offset,y])
        self.d17=text.Gauge(self.bg, 'FT','%', [x+6*offset,y])
        

        ## Row 2
        y=y+120
        self.d21=text.Gauge(self.bg, 'Load','%', [x+0*offset,y])
        self.d22=text.Gauge(self.bg, 'Duty','%', [x+1*offset,y])
        self.d23=text.Gauge(self.bg, 'PW','ms', [x+2*offset,y])
        self.d24=text.Gauge(self.bg, 'Spark','°', [x+3*offset,y])
        self.d25=text.Gauge(self.bg, 'VVT','°', [x+4*offset,y])
        self.d26=text.Gauge(self.bg, 'Knockr','°', [x+5*offset,y])
        self.d27=text.Gauge(self.bg, 'HIDET_SW','', [x+6*offset,y])

        ## Row 3
        y=y+120
        self.d31=text.Gauge(self.bg, 'Coolant','°C', [x+0*offset,y])
        self.d32=text.Gauge(self.bg, 'Air','°C', [x+1*offset,y])
        self.d33=text.Gauge(self.bg, 'Fan','', [x+2*offset,y])
        self.d34=text.Gauge(self.bg, 'TP','%', [x+3*offset,y])
        self.d35=text.Gauge(self.bg, 'ETC_DSD','°', [x+4*offset,y])
        self.d36=text.Gauge(self.bg, 'ETC_ACT','°', [x+5*offset,y])
        self.d37=text.Gauge(self.bg, 'VBAT','V', [x+6*offset,y])
      

        #self.OILP=text.Gauge(screen, 'OIL_Pr','bar', [x+2*offset,y])
        #self.MAFV=text.Gauge(screen, 'MAF_V','V', [x+2*offset,y])
        #self.OILT=text.Gauge(screen, 'OIL_Tmp','°C', [x+3*offset,y])  



        y=y+120
        self.d41=text.Gauge(self.bg, 'IMRC','', [x+0*offset,y])
        self.d42=text.Gauge(self.bg, 'IMTV','', [x+1*offset,y])
        self.d43=text.Gauge(self.bg, 'INGEAR','', [x+2*offset,y])
        self.d44=text.Gauge(self.bg, 'BOO','', [x+3*offset,y])
        self.d45=text.Gauge(self.bg, 'PSP','', [x+4*offset,y])
        self.d46=text.Gauge(self.bg, 'ACCS_SW','', [x+5*offset,y])
        self.d47=text.Gauge(self.bg, '','', [x+6*offset,y])

        
        
    def display(self):

        ## Blit the background
        self.screen.blit(self.bg, (0,0));
        
        ## then draw the moving values
        self.rpm.draw(vars.PID_RPM)
        self.gearbox.draw()

        self.d11.draw(self.screen,vars.PID_RPM)
        self.d12.draw(self.screen,vars.PID_VSS)
        self.d13.draw(self.screen,vars.PID_MAP)
        #self.d14.draw(self.screen,vars.PID_GEAR)
        self.d15.draw(self.screen,vars.PID_MAF)
        self.d16.draw(self.screen,vars.PID_EQ_RAT11)
        self.d17.draw(self.screen,vars.PID_FT)

        self.d21.draw(self.screen,vars.PID_LOAD_CALC)
        self.d22.draw(self.screen,vars.PID_INJDUTYCYCLE)
        self.d23.draw(self.screen,vars.MODE22_FUEL_PW)
        self.d24.draw(self.screen,vars.PID_SPARKADV)
        self.d25.draw(self.screen,vars.MODE22_VT_ACT)
        self.d26.draw(self.screen,vars.MODE22_KNOCKR)
        self.d27.draw(self.screen,vars.MODE22_HIDET_SW)

        self.d31.draw(self.screen,vars.PID_ECT)
        self.d32.draw(self.screen,vars.PID_IAT)
        self.d33.draw(self.screen,vars.MODE22_FAN)
        self.d34.draw(self.screen,vars.PID_TP)
        self.d35.draw(self.screen,vars.MODE22_ETC_DSD_DEG)
        self.d36.draw(self.screen,vars.MODE22_ETC_ACT_DEG)
        self.d37.draw(self.screen,vars.PID_VPWR)

        self.d41.draw(self.screen,vars.MODE22_IMRC_SW)
        self.d42.draw(self.screen,vars.MODE22_IMTV_SW)
        self.d43.draw(self.screen,vars.MODE22_INGEAR_SW)
        self.d44.draw(self.screen,vars.MODE22_BOO_SW)
        self.d45.draw(self.screen,vars.MODE22_PSP_SW)
        self.d46.draw(self.screen,vars.MODE22_ACCS_SW)

 


        






        