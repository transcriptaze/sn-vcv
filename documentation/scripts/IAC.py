import sys
import mido

port_name = "IAC Driver Bus 1"
midi_path = sys.argv[1] if len(sys.argv) > 1 else "arabesque.mid"

mid = mido.MidiFile(midi_path)

with mido.open_output(port_name) as outport:
    outport.send(mido.Message("start"))

    try:
        for msg in mid.play():
            outport.send(msg)
    finally:
        for ch in range(16):
            outport.send(mido.Message("control_change", channel=ch, control=123, value=0))        
            outport.send(mido.Message("control_change", channel=ch, control=123, value=0))

        outport.send(mido.Message("stop"))
