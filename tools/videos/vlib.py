import subprocess,numpy as np,cv2,os,sys,glob
sys.path.insert(0,'@ROOT@/vid/up')
from tden import read
from avi import parse
from enc import SRC
def game(f):
    v=(f+.5).astype(np.int32).clip(0,255);r5=v[...,0]>>3;g6=v[...,1]>>2;b5=v[...,2]>>3
    return np.minimum(255,2*np.dstack([r5<<3|r5>>2,g6<<2|g6>>4,b5<<3|b5>>2])).astype(np.float32)
