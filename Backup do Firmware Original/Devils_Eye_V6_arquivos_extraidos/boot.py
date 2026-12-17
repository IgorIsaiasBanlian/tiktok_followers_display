import esp,time
import gc9a01
from machine import Pin, SPI
esp.osdebug(None)
key2 = Pin(19, Pin.IN, Pin.PULL_UP)
if key2.value()==0:
    print('stop')
else:
    key2=Pin(1, Pin.IN, Pin.PULL_UP)
    key2=Pin(3, Pin.IN, Pin.PULL_UP)
    import main2

