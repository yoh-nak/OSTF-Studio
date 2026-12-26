# SPDX-License-Identifier: GPL-3.0-only
"""Run from the Studio root with 64-bit CPython on Windows after a Release build."""
from pathlib import Path
import uuid
import ctypes as ct
bundle=Path('build-win-plugins/StudioEffects/Release/OSTF Formant Singer.vst3')
binary=bundle/'Contents/x86_64-win'/bundle.name
dll=ct.WinDLL(str(binary.resolve()))
ptr=ct.c_void_p
dll.InitDll.restype=ct.c_bool
assert dll.InitDll()
dll.GetPluginFactory.restype=ptr
factory=dll.GetPluginFactory()
assert factory
# FUnknown slots 0..2, then IPluginFactory slots 3..6. PClassInfo is 16+4+32+64 bytes.
def call(obj,i,*args):
 return ct.WINFUNCTYPE(ct.c_int32,ptr,*args)(ct.cast(obj,ct.POINTER(ct.POINTER(ptr)))[0][i])
count=call(factory,4)(factory)
assert 0<count<100
created=False
for i in range(count):
 data=ct.create_string_buffer(116)
 assert call(factory,5,ct.c_int32,ptr)(factory,i,data)==0
 name=data.raw[52:].split(b'\0')[0]
 category=data.raw[20:52].split(b'\0')[0]
 print(name,category)
 if category==b'Audio Module Class':
  assert name==b'OSTF Formant Singer'
  component=ptr()
  # IComponent uses COM GUID byte order on Windows.
  iid=uuid.UUID('E831FF31-F2D5-4301-928E-BBEE25697802').bytes_le
  assert call(factory,6,ptr,ptr,ptr)(factory,data,iid,ct.byref(component))==0 and component
  created=True
  print("component created")
  call(component,2)(component)
call(factory,2)(factory)
assert dll.ExitDll()
assert created
print("factory closed")