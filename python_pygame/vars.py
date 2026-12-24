import can
import threading
import time
from datetime import datetime
import os
import csv
import gpsnav

vbat=0

running=True
flag_simu=False
flag_pause=False
flag_record=False

rate=0.0001 ## 0.1ms


stats={}
stats_samples_group=[{}]*9

def init():

#ip link set can0 type can bitrate 500000
    global flag_simu, stats,stats_samples_group

    print(f"Total number of PIDS={count_PIDS(0)}")
    for i in range(1,9,1):
        print(f"sample group {i} number of PIDS={count_PIDS(i)}")
    

    stats = {'nb_tx':0, 'nb_rx':0}
    stats_samples_group=[{'nb_tx':0, 'nb_rx':0} for x in range(9)] ## attentoin ne marche pas avec la définition suivante [{'nb_tx':0, 'nb_rx':0}]*9

    try:
        
        filters= [
            { "can_id":0x7E8,"can_mask": 0x7FF, "extended": False}
        ]
        
        bus=can.ThreadSafeBus(channel="can0", bustype="socketcan", can_filters=filters)
        #bus=can.ThreadSafeBus(channel="can0", bustype="socketcan")
    except:
        print("Warning, no CAN, enable simulation mode")
        flag_simu=True
        bus=None

    if flag_simu==False:

        recv_thread=threading.Thread(target=recv_pids, args=(bus,))
        recv_thread.start()
        
        send_thread=threading.Thread(target=send_pids, args=(bus,))
        send_thread.start()
        
        pid_thread=threading.Thread(target=expire_pids)
        pid_thread.start()    
    

    if flag_simu==True:
        sim_thread=threading.Thread(target=update_sim)
        sim_thread.start()
    
    print("vars init")

def stop():
    global running
    running=False

##PID def : see ISO 15031-5

PID_FUELSYS={ "sample_group":1, "pid":0x3, "scaling":0.00390625,"offset":0, "value":"-", "lastupdate":0, "name":"FUELSYS","unit":"", 'size':16, 'digits':0, 'enum':{0:'OFF',1:'OL_LOWT',2:'CLOSED',4:'OPEN',8:'OL_FAIL','-':'-'}}
PID_LOAD_CALC={ "sample_group":1, "pid":0x4, "scaling":0.392156862745098,"offset":0, "value":"-", "lastupdate":0, "name":"LOAD","unit":"%", 'size':8, 'digits':0}
PID_ECT={ "sample_group":3, "pid":0x5, "scaling":1,"offset":-40, "value":"-", "lastupdate":0, "name":"ECT","unit":"°C", 'size':8, 'digits':0}

PID_STFT={ "sample_group":1, "pid":0x6, "scaling":0.78125,"offset":-100, "value":"-", "lastupdate":0, "name":"STFT","unit":"%", 'size':8, 'digits':1}
PID_LTFT={ "sample_group":1, "pid":0x7, "scaling":0.78125,"offset":-100, "value":"-", "lastupdate":0, "name":"LTFT","unit":"%", 'size':8, 'digits':1}
PID_FT={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"FT","unit":"%", 'size':8, 'digits':1}

PID_MAP={ "sample_group":1, "pid":0xB, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"MAP","unit":"kPa", 'size':8, 'digits':0}
PID_RPM={ "sample_group":1, "pid":0xc, "scaling":0.25,"offset":0, "value":"-", "lastupdate":0, "name":"RPM","unit":"rpm", 'size':16, 'digits':0}
PID_VSS={ "sample_group":1, "pid":0xd, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"VSS","unit":"km/h", 'size':8, 'digits':0}
PID_SPARKADV={ "sample_group":1, "pid":0xe, "scaling":0.5,"offset":-64, "value":"-", "lastupdate":0, "name":"SPARK","unit":"°", 'size':8, 'digits':0}
PID_IAT={ "sample_group":3, "pid":0xf, "scaling":1,"offset":-40, "value":"-", "lastupdate":0, "name":"IAT","unit":"°C", 'size':8, 'digits':0}
PID_MAF={ "sample_group":1, "pid":0x10, "scaling":0.01,"offset":0, "value":"-", "lastupdate":0, "name":"MAF","unit":"g/s", 'size':16, 'digits':0}
PID_TP={ "sample_group":1, "pid":0x11, "scaling":0.392156862745098,"offset":0, "value":"-", "lastupdate":0, "name":"TP","unit":"%", 'size':8, 'digits':0}

PID_EQ_RAT11={ "sample_group":1, "pid":0x34, "scaling":2/65535,"offset":0, "value":"-", "lastupdate":0, "name":"λ","unit":"λ", 'size':16, 'digits':2}

PID_VPWR={ "sample_group":5, "pid":0x42, "scaling":0.001,"offset":0, "value":"-", "lastupdate":0, "name":"VPWR","unit":"V", 'size':16, 'digits':1}
PID_LOAD_ABS={ "sample_group":1, "pid":0x43, "scaling":100/255,"offset":0, "value":"-", "lastupdate":0, "name":"LOADABS","unit":"%", 'size':8, 'digits':0}
PID_EQ_RAT={ "sample_group":1, "pid":0x44, "scaling":2/65535,"offset":0, "value":"-", "lastupdate":0, "name":"EQ_RAT","unit":"λ", 'size':16, 'digits':1}

PID_OILT={ "sample_group":1, "pid":0x00, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"OILT","unit":"°C", 'size':8, 'digits':0}
PID_OILP={ "sample_group":1, "pid":0x00, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"OILP","unit":"PSI", 'size':8, 'digits':1}

PID_GEAR={ "sample_group":1, "pid":0x00, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"GEAR","unit":"", 'size':8, 'digits':0}

PID_INJDUTYCYCLE={ "sample_group":1, "pid":0x00, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"DUTY","unit":"%", 'size':8, 'digits':0}

MODE22_FUEL_PW={ "sample_group":1, "pid":0x1410, "scaling":0.008,"offset":0, "value":"-", "lastupdate":0, "name":"FUEL_PW","unit":"ms", 'size':16, 'digits':1}
MODE22_KNOCKR={ "sample_group":1, "pid":0x1746, "scaling":0.3521126761,"offset":0, "value":"-", "lastupdate":0, "name":"KNOCKR","unit":"°", 'size':8, 'digits':0}
MODE22_MAFV={ "sample_group":1, "pid":0x1177, "scaling":1/4096,"offset":0, "value":"-", "lastupdate":0, "name":"MAF_V","unit":"V", 'size':16, 'digits':2}

MODE22_SW1={ "sample_group":1, "pid":0x1101, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"SW1","unit":"-", 'size':8, 'digits':0}
MODE22_SW2={ "sample_group":6, "pid":0x1103, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"SW2","unit":"-", 'size':8, 'digits':0}
MODE22_SW3={ "sample_group":6, "pid":0x0967, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"SW3","unit":"-", 'size':8, 'digits':0}
MODE22_SW4={ "sample_group":6, "pid":0x1706, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"SW4","unit":"-", 'size':8, 'digits':0}
MODE22_SW5={ "sample_group":6, "pid":0x160D, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"SW5","unit":"-", 'size':8, 'digits':0}

MODE22_ACCS_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"ACCS_SW","unit":"-", 'size':1,'bitpos':0, 'digits':0}
MODE22_BOO_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"BOO_SW","unit":"-", 'size':1,'bitpos':1, 'digits':0}
MODE22_INGEAR_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"INGEAR_SW","unit":"-", 'size':1,'bitpos':3, 'digits':0}
MODE22_PSP_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"PSP_SW","unit":"-", 'size':1,'bitpos':7, 'digits':0}

MODE22_FAN1_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"FAN1_SW","unit":"-", 'size':1,'bitpos':2, 'digits':0}
MODE22_FAN2_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"FAN2_SW","unit":"-", 'size':1,'bitpos':3, 'digits':0}
MODE22_IMRC_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"IMRC_SW","unit":"-", 'size':1,'bitpos':4, 'digits':0}

MODE22_IMTV_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"IMTV_SW","unit":"-", 'size':1,'bitpos':1, 'digits':0}

MODE22_FAN3_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"FAN3_SW","unit":"-", 'size':1,'bitpos':2, 'digits':0}

MODE22_FAN={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"FAN3_SW","unit":"-", 'size':1,'bitpos':2, 'digits':0,'enum':{0:'OFF',1:'LOW',2:'MED',3:'FULL','-':'-'}}

MODE22_HIDET_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"HIDET_SW","unit":"-", 'size':1,'bitpos':0, 'digits':0}
MODE22_LAMBDA_SW={ "sample_group":1, "pid":0x0, "scaling":1,"offset":0, "value":"-", "lastupdate":0, "name":"LAMBDA_SW","unit":"-", 'size':1,'bitpos':6, 'digits':0}

MODE22_ETC_DSD_DEG={ "sample_group":2, "pid":0x091A, "scaling":0.001953125,"offset":0, "value":"-", "lastupdate":0, "name":"ETC_DSD_DEG","unit":"°", 'size':16, 'digits':0}
MODE22_ETC_ACT_DEG={ "sample_group":2, "pid":0x093C, "scaling":0.001953125,"offset":0, "value":"-", "lastupdate":0, "name":"ETC_ACT_DEG","unit":"°", 'size':16, 'digits':0}

MODE22_APP={ "sample_group":2, "pid":0x1340, "scaling":0.3921568627,"offset":0, "value":"-", "lastupdate":0, "name":"APP","unit":"%", 'size':8, 'digits':0}

MODE22_VT_ACT={ "sample_group":2, "pid":0x16CD, "scaling":0.0625,"offset":0, "value":"-", "lastupdate":0, "name":"VVT","unit":"°", 'size':16, 'digits':0}

PIDS=[PID_FUELSYS,PID_LOAD_CALC,PID_ECT,PID_STFT,PID_LTFT,PID_MAP,PID_RPM,PID_VSS,PID_SPARKADV,PID_IAT,PID_MAF,PID_TP,PID_EQ_RAT11,PID_VPWR,PID_LOAD_ABS,PID_EQ_RAT,PID_OILT,PID_OILP,PID_INJDUTYCYCLE,PID_GEAR]
MODE22=[MODE22_FUEL_PW,MODE22_KNOCKR,MODE22_MAFV,MODE22_SW1,MODE22_SW2,MODE22_SW3,MODE22_SW4,MODE22_SW5,MODE22_ETC_DSD_DEG,MODE22_ETC_ACT_DEG,MODE22_APP,MODE22_VT_ACT,MODE22_ACCS_SW,MODE22_BOO_SW,MODE22_INGEAR_SW,MODE22_PSP_SW,MODE22_FAN1_SW,MODE22_FAN2_SW,MODE22_FAN3_SW,MODE22_IMRC_SW,MODE22_HIDET_SW,MODE22_LAMBDA_SW,MODE22_IMTV_SW]

def count_PIDS(sample_group):
    global PIDS,MODE22
    nb_pids=0
    for p in PIDS:
        if p['pid']!= 0:
            if sample_group==0 or p['sample_group']==sample_group:
                nb_pids=nb_pids+1

    for p in MODE22:
        if p['pid']!= 0:
            if sample_group==0 or p['sample_group']==sample_group:
                nb_pids=nb_pids+1

    return nb_pids

def expire_pids():
    
    global running, PIDS
    
    timeout=3 ## secondes
    
    while running:
        currenttime=time.monotonic()
        for p in PIDS:
            delta=currenttime - (p['lastupdate'])
            if delta>=timeout:
                #print(f"{p['name']} delta={delta}")
                p['value']='-'
        time.sleep(timeout/2) ## PID expires after timeout : check twice 


    print("end expire_pids")  

def send_pids(bus):
    
    print(f"send_pids started")
    
    global running, PIDS,MODE22, stats,rate,stats_samples_group
    sample_cycle=1
    while running and not flag_simu:

        time.sleep(0.005)

        for p in PIDS:
            if p['pid']!= 0:

                #print(f"sample_cycle={sample_cycle} p['sample_group']={p['sample_group']} = {sample_cycle%(p['sample_group'])}")

                if sample_cycle%(p['sample_group'])==0 :
                    ms=can.Message(arbitration_id=0x7e0, data=[2,1,p['pid'],0,0,0,0,0], is_extended_id=False )

                    try:
                        bus.send(ms)
                        stats['nb_tx']=stats['nb_tx']+1

                        stats_samples_group[p['sample_group']]['nb_tx']=stats_samples_group[p['sample_group']]['nb_tx']+1

                       # print(f"stats_samples_group[{p['sample_group']}]['nb_tx']={stats_samples_group[p['sample_group']]['nb_tx']}")

                        time.sleep(rate)  
                    except can.CanError as e:
                        print(f"pids {p['name']} can error send")
                        print(e)
                        #time.sleep(rate) ## if error, ignore and continue as if the PID was sent
                        pass
                #else:
                #    print("toto")
            #    time.sleep(rate) ## PID=0x00, just skip it
            
            if running==False:
                break

        for p in MODE22:
            if p['pid']!= 0:
                if sample_cycle%p['sample_group']==0 :
                    ms=can.Message(arbitration_id=0x7e0, data=[3,0x22,(p['pid']>>8)&0xff,p['pid']&0xff,0,0,0,0], is_extended_id=False )

                    try:
                        bus.send(ms)
                        stats['nb_tx']=stats['nb_tx']+1
                        stats_samples_group[p['sample_group']]['nb_tx']=stats_samples_group[p['sample_group']]['nb_tx']+1
                        time.sleep(rate)  
                    except can.CanError:
                        #print(f"mode22 {p['name']} can error send")
                        #time.sleep(rate) ## if error, ignore and continue as if the PID was sent
                        pass
            #else:
            #    time.sleep(rate) ## PID=0x00, just skip it
            
            if running==False:
                break



        sample_cycle=(sample_cycle)%128+1
    print("end send_pids")  

def increase_rate():
    global rate
    rate=rate-0.0002

    if rate <=0.0001: 
        rate=0.0001
    print(f"increase_rate : {rate}")


def decrease_rate():
    global rate
    rate=rate+0.0002
    if rate >= 0.4:
        rate=0.4
    print(f"decrease_rate : {rate}")

   
def set_pause(set_pause):
    global flag_pause
    flag_pause=set_pause


def recv_pids(bus):
    global running, PIDS,MODE22, stats,stats_samples_group
    print("recv_pids started")
    
    while running and not flag_simu:
        
        mr=None
        try:
            mr=bus.recv() # Timeout in sec
        except can.CanError:
            time.sleep(0.1)
            pass
        
        if mr != None:
            if mr.arbitration_id == 0x7e8:
                if mr.dlc==8:
                    if mr.data[1]==0x41:
                        received_pid=mr.data[2]
                        for p in PIDS:
                            if received_pid==p['pid']:

                                if p['size'] == 16:
                                    raw_data=(mr.data[3]<<8)+mr.data[4]
                                else:
                                    raw_data=mr.data[3]
                                if p['digits'] > 0:
                                    p["value"]=round(raw_data*p['scaling'] + p['offset'] ,p['digits'])
                                else:
                                    p["value"]=round(raw_data*p['scaling'] + p['offset'])
                                p["lastupdate"]=time.monotonic()
                                #print(p)
                                stats['nb_rx']=stats['nb_rx']+1

                                #if p['name']=='RPM':
                                stats_samples_group[p['sample_group']]['nb_rx']=stats_samples_group[p['sample_group']]['nb_rx']+1
                                
                    if mr.data[1]==0x62:
                        received_pid=((mr.data[2])<<8)+mr.data[3]
                        for p in MODE22:
                            if received_pid==p['pid']:

 
                                if p['size'] == 16:
                                    raw_data=(mr.data[4]<<8)+mr.data[5]
                                else:
                                    raw_data=mr.data[4]
                                if p['digits'] > 0:
                                    p["value"]=round(raw_data*p['scaling'] + p['offset'] ,p['digits'])
                                else:
                                    p["value"]=round(raw_data*p['scaling'] + p['offset'])
                                p["lastupdate"]=time.monotonic()
                                #print(p)


                                ## Special SW cases

                                if received_pid==MODE22_SW1['pid']:
                                    
                                    pp=MODE22_ACCS_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]

                                    pp=MODE22_BOO_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]

                                    pp=MODE22_INGEAR_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]

                                    pp=MODE22_PSP_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]


                                    #print(f'ingear={ MODE22_INGEAR_SW["value"]}')


                                elif received_pid==MODE22_SW2['pid']:
                                    pp=MODE22_FAN1_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]

                                    pp=MODE22_FAN2_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]

                                    pp=MODE22_IMRC_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]

                                elif received_pid==MODE22_SW3['pid']:
                                    pp=MODE22_FAN3_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]

                                elif received_pid==MODE22_SW4['pid']:
                                    pp=MODE22_HIDET_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]           
                                    pp=MODE22_LAMBDA_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]  

                                elif received_pid==MODE22_SW5['pid']:
                                    pp=MODE22_IMTV_SW
                                    pp["value"]=(p["value"]>>pp["bitpos"] )& 1
                                    pp["lastupdate"]=p["lastupdate"]

                                stats['nb_rx']=stats['nb_rx']+1
                                stats_samples_group[p['sample_group']]['nb_rx']=stats_samples_group[p['sample_group']]['nb_rx']+1

        #else:
        #    time.sleep(0.0005) ## Error, give some time

        ## calculated value
        update_calculated_values()


    print("end recv_pids")


def update_calculated_values():

        ## calculated value
    if isinstance(PID_RPM['value'], (int, float)) and isinstance(MODE22_FUEL_PW['value'],(int,float)):
        PID_INJDUTYCYCLE['value']=PID_RPM['value']*MODE22_FUEL_PW['value']/1200
        PID_INJDUTYCYCLE["lastupdate"]=time.monotonic()

    if isinstance(PID_LTFT['value'], (int, float)) and isinstance(PID_STFT['value'],(int,float)):
        PID_FT['value']=PID_LTFT['value']+PID_STFT['value']
        PID_FT["lastupdate"]=time.monotonic()

    if isinstance(MODE22_FAN1_SW['value'], (int, float)) and isinstance(MODE22_FAN2_SW['value'],(int,float)) and isinstance(MODE22_FAN3_SW['value'],(int,float)):

        if MODE22_FAN1_SW['value']==0 and MODE22_FAN2_SW['value']==0 and MODE22_FAN3_SW['value']==0:
            MODE22_FAN['value']=0
        if MODE22_FAN1_SW['value']==1 and MODE22_FAN2_SW['value']==0 and MODE22_FAN3_SW['value']==0:
            MODE22_FAN['value']=1
        elif MODE22_FAN1_SW['value']==1 and MODE22_FAN2_SW['value']==0 and MODE22_FAN3_SW['value']==1:
            MODE22_FAN['value']=2
        elif MODE22_FAN1_SW['value']==1 and MODE22_FAN2_SW['value']==1 and MODE22_FAN3_SW['value']==1:
            MODE22_FAN['value']=3

        MODE22_FAN["lastupdate"]=time.monotonic()


    if isinstance(MODE22_INGEAR_SW['value'], (int, float)) and isinstance(PID_VSS['value'],(int,float)) and isinstance(PID_RPM['value'],(int,float)):
        
        #Gear=(
        # 100*[SpeedKPH]*[Field.INGEAR_SW] < 0.832396*[Field.RPM] * 1.07 ? 1 \: 
        # 100*[SpeedKPH]*[Field.INGEAR_SW] < 1.3842075*[Field.RPM] * 1.07 ? 2 \: 
        # 100*[SpeedKPH]*[Field.INGEAR_SW] < 1.9854687*[Field.RPM]* 1.07 ? 3 \: 
        # 100*[SpeedKPH]*[Field.INGEAR_SW] < 2.613525*[Field.RPM]* 1.07 ? 4 \: 
        # 100*[SpeedKPH]*[Field.INGEAR_SW] < 3.0890465*[Field.RPM]* 1.07 ? 5\:  
        # 100*[SpeedKPH]*[Field.INGEAR_SW] < 3.6657682*[Field.RPM]* 1.07 ? 6\: 9)

        a=100*PID_VSS['value']*MODE22_INGEAR_SW['value']
        
        if a==0:
            PID_GEAR['value']=0
        elif a < 0.832396*1.07*PID_RPM['value']:
            PID_GEAR['value']=1
        elif a < 1.3842075*1.07*PID_RPM['value']:
            PID_GEAR['value']=2
        elif a < 1.9854687*1.07*PID_RPM['value']:
            PID_GEAR['value']=3
        elif a < 2.613525*1.07*PID_RPM['value']:
            PID_GEAR['value']=4
        elif a < 3.0890465*1.07*PID_RPM['value']:
            PID_GEAR['value']=5
        elif a < 3.6657682*1.07*PID_RPM['value']:
            PID_GEAR['value']=6
        else:
            PID_GEAR['value']=9


        PID_GEAR["lastupdate"]=time.monotonic()

    else:
        PID_GEAR['value']='-'



def update_sim():

    global running

    global PIDS

    lambda_offset=0.005
    stft_offset=1
    ltft_offset=0.5

    for p in PIDS:

        if(p["name"]=="VSS"):
            p["value"]=50.0

        if(p["name"]=="RPM"):
            p["value"]=6000.0

        elif(p["name"]=="MAF"):
            p["value"]=0.0

        elif(p["name"]=="MAP"):
            p["value"]=0.0

        elif(p["name"]=="TP"):
            p["value"]=1.15
        
        elif(p["name"]=="λ"):
            p["value"]=1.0
            

        elif(p["name"]=="STFT"):
            p["value"]=0.0
            
        elif(p["name"]=="LTFT"):
            p["value"]=0.0
            
        elif(p["name"]=="FUELSYS"):
            p["value"]=8

        else:
            p["value"]=0.0

    for p in MODE22:

        if(p["name"]=="FAN1_SW"):
            p["value"]=0

        if(p["name"]=="FAN2_SW"):
            p["value"]=0

        if(p["name"]=="FAN3_SW"):
            p["value"]=0

        if(p["name"]=="INGEAR_SW"):
            p["value"]=1

    while running:

        time.sleep(0.1)

        for p in PIDS:

            stats['nb_rx']=stats['nb_rx']+1
            stats['nb_tx']=stats['nb_tx']+1

            


            if flag_pause==False:
                if(p["name"]=="VSS"):
                    p["value"]=(p["value"]+1)%215

                if(p["name"]=="RPM"):
                    p["value"]=(p["value"]+112)%7200
                    

                if(p["name"]=="MAF"):
                    p["value"]=(p["value"]+1)%160
                    

                if(p["name"]=="MAP"):
                    p["value"]=(p["value"]+5)%110
                    

                if(p["name"]=="TP"):
                    p["value"]=(p["value"]+1)%100
                    
                
                if(p["name"]=="λ"):
                    p["value"]=(p["value"]+lambda_offset)
                    if(p["value"]>1.6 or p["value"]<0.6):
                        lambda_offset=-lambda_offset
                    

                if(p["name"]=="STFT"):
                    p["value"]=(p["value"]+stft_offset)
                    if(p["value"]>20 or p["value"]<-20):
                        stft_offset=-stft_offset
                    

                if(p["name"]=="LTFT"):
                    p["value"]=(p["value"]+ltft_offset)
                    if(p["value"]>20 or p["value"]<-20):
                        ltft_offset=-ltft_offset
                    
                

                if(p["name"]=="KNOCKR"):
                    p["value"]=(p["value"]+1)%50
                    
                if(p["name"]=="FUELSYS"):
                    if p["value"]==0:
                        p["value"]=1
                    else:
                        p["value"]=(p["value"]*2)%16

        for p in MODE22:
            stats['nb_rx']=stats['nb_rx']+1
            stats['nb_tx']=stats['nb_tx']+1
            

            if flag_pause==False:
                
                if(p["name"]=="FAN1_SW"):
                        
                        p["value"]=(p["value"]+1)%1

                if(p["name"]=="FAN2_SW"):
                        p["value"]=(p["value"]+1)%1

                if(p["name"]=="FAN3_SW"):
                        p["value"]=(p["value"]+1)%1

        update_calculated_values()

    print("end sim")


def record_pids():

    global running, PIDS,MODE22, record_thread_running,flag_record
    
    print("record_pids thread START")
    

    csvfile=None
    try:
        date=datetime.now().strftime('%Y%m%d-%H%M%S')
        filename=f"record_{date}.csv"
        csvfile=open(filename,'w',newline='')
        csvwriter=csv.writer(csvfile)


        row=["sample","time"]

        for p in PIDS:
            row.append(p['name'])
        for p in MODE22:
            row.append(p['name'])

        row.append('gpslat')
        row.append('gpslon')
        row.append('gpsaltmsl')
        row.append('gpsspeed')
        row.append('gpsmode')
        row.append('gpstime')

        csvwriter.writerow(row)
        record_thread_running=True
        flag_record=True
    except:
        print("Cannot open csv")
        record_thread_running=False


    sample=0
    t0=time.time()
    row=[]
    while record_thread_running==True and running==True:

        row=[sample,round(time.time()-t0,3)]

        for p in PIDS:
            row.append((p['value']))
        for p in MODE22:
            row.append((p['value']))

        row.append(gpsnav.gpsvalue['lat'])
        row.append(gpsnav.gpsvalue['lon'])
        row.append(gpsnav.gpsvalue['altMSL'])
        row.append(gpsnav.gpsvalue['speed']*3.6) ## Convert in km/h
        row.append(gpsnav.gpsvalue['mode'])
        row.append(gpsnav.gpsvalue['time'])

        csvwriter.writerow(row)
        csvfile.flush()

        sample=sample+1
        time.sleep(0.010)


    if csvfile != None:
        csvfile.flush()
        csvfile.close()

    print("record_pids thread EXIT")
            
        
def start_record():

    global flag_record

    print("start_record")
    flag_record=True
    
    record_thread=threading.Thread(target=record_pids)
    record_thread.start()  
    
        



def stop_record():

    global flag_record,record_thread_running

    print("stop_record")
    flag_record=False

    try:
        record_thread_running=False
    except:
        print("Cannot close csv")
        pass




       




