import threading
import time
from datetime import datetime
import os
import struct
import pygame
import evdev
from select import select

running=True
touchscreen_found=False

def init():

    th_touchscreen=threading.Thread(target=touchscreen)
    th_touchscreen.start()


def stop():
    global running
    running=False
    print("touchscreen stop")

def touchscreen():

    global running,touchscreen_found
    
    print("touchscreen started")

    
    devices = [evdev.InputDevice(fn) for fn in evdev.list_devices()]
    for device in devices:
        
        print(device.fn, device.name, device.phys)

        if "QDtech" in device.name:
            devev = evdev.InputDevice(device.fn)
            touchscreen_found=True
            break
        else:
            print("No QDtech touchscreen detected")
            touchscreen_found=False
    
    if touchscreen_found==True:

        X=0
        Y=0
        
        old_time=int(time.time()*1000)
        flag_touch=False
        while running:

            r,w,x = select([devev], [], [], 0.05)

            if r:
                for event in devev.read() : 
                    #print(event)    
                    if event.type == evdev.ecodes.EV_ABS :
                        if event.code==evdev.ecodes.ABS_X:
                            X=event.value
                        elif event.code==evdev.ecodes.ABS_Y :
                            Y=event.value
                        #print(event)
                        
                    if (event.type == evdev.ecodes.EV_KEY ) and (event.code==evdev.ecodes.BTN_TOUCH):
                        flag_touch=True

            else:

                currtime=int(time.time()*1000)
                delta=currtime-old_time

                if(delta>100): ## in ms
                    if flag_touch == True:
                        flag_touch=False
                        print("Touch release")
                        old_time=currtime
                        ev=pygame.event.Event(pygame.USEREVENT,{'X':X, 'Y':Y})
                        pygame.event.post(ev)

                    





    print(" end touchscreen") 
            

