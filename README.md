# Welcome to loudlight!
I have no idea why you're here, this is a __very__ niche project...

## What *is* loudlight
It's an ESP32 dev board with a microphone + switch attached to it, configured to send commands to a Wiz light. 

If the microphone picks up a noise above its threshold for a set number of cycles within a given time window, the Wiz light will flash red. Otherwise, we use the switch to swap between some nice preset colors. 

It's mostly to make sure I'm not being too loud while gaming, but it could also serve as a starting point for a Wiz light library! 

## TODO...
Right now communication with the Wiz light is a one-way street where I'm just sending UDP packets filled with json and praying, but the device does indeed respond...

It seems like it would be pretty straightforward to implement something like [pywizlight](https://github.com/sbidy/pywizlight) for anything that can utilize Wifi/WifiUdp (modulo all of their asyncio business), but I will leave that as a TODO for another day. 