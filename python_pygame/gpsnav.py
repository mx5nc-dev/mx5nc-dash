from gps import *
import threading
import time
from datetime import datetime
from dateutil import parser
import os

gpsvalue=dict()

gpsd=None

gpstime_sync=False

running=True
def init():
    os.system("ubxtool -p RESET")
    os.system("ubxtool -p CFG-RATE,500,1") ##0.2=5 Hz 0.1=10Hz
    gpsd=gps(mode=WATCH_ENABLE, verbose=8, reconnect=True)


    th_gps=threading.Thread(target=recv_gps, args=(gpsd,))
    th_gps.start()

    


def stop():
    global running
    running=False

    print("gps stop")

def recv_gps( gpsd):
    global running, gpsvalue, gpstime_sync
    print("recv_gps started")

    gpsvalue['lat']=0
    gpsvalue['lon']=0
    gpsvalue['speed']=0
    gpsvalue['time']=0
    gpsvalue['mode']=0
    gpsvalue['altMSL']=0

    flag_first_time=False

    while running:

        isdata= gpsd.waiting(1)


        #print(f"isdata={isdata}")

        if isdata != False:

            gpsd.read()

            #print(gpsd)

            gpsvalue['lat']=gpsd.fix.latitude
            gpsvalue['lon']=gpsd.fix.longitude
            gpsvalue['speed']=gpsd.fix.speed
            gpsvalue['time']=gpsd.utc
            gpsvalue['mode']=gpsd.fix.mode
            gpsvalue['altMSL']=gpsd.fix.altMSL

            if flag_first_time == False:
            
                if gpsvalue['time'] != "":

                    #print(f"gpstime={gpsvalue['time']}")
                    
                    

                    #print(f"gpstime={gps_time}")

                    try:

                        currenttime=parser.isoparse(gpsvalue['time'])

                        #currenttime=datetime.fromisoformat(gpsvalue['time'][:-1])
                        print(f"settime={currenttime} {currenttime.timestamp()}")
                    except:
                        pass

                    try:
                        time.clock_settime(time.CLOCK_REALTIME, currenttime.timestamp())
                        flag_first_time=True
                        gpstime_sync=True
                    except PermissionError:
                        print("Permission error, please sudo setcap CAP_SYS_TIME+ep /usr/bin/python3.7")
                    except:
                        pass


                

           

    print(" end recv_gps") 
            

