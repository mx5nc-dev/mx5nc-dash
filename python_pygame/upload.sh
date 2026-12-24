#!/bin/bash

IP=$1

scp -r mxdash.py no_dash.py vars.py gpsnav.py global_vars.py touchscreen.py status_bar.py test.py dashboards widgets pi@${IP}:/home/pi/gauge
