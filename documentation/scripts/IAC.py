import sys
import mido
import time

port_name = "IAC Driver Bus 1"
midi_path = sys.argv[1] if len(sys.argv) > 1 else "arabesque.mid"

mid = mido.MidiFile(midi_path)

mmc_record_strobe = mido.Message("sysex", data=[0x7F, 0x7F, 0x06, 0x06])
mmc_record_exit = mido.Message("sysex", data=[0x7F, 0x7F, 0x06, 0x07])
mmc_stop = mido.Message("sysex", data=[0x7F, 0x7F, 0x06, 0x01])

record_arm = mido.Message("control_change", channel=0, control=21, value=127)
record_disarm = mido.Message("control_change", channel=0, control=21, value=0)
record_start = mido.Message("control_change", channel=0, control=20, value=127)
record_stop  = mido.Message("control_change", channel=0, control=20, value=0)

with mido.open_output(port_name) as outport:
    for ch in range(16):
        outport.send(mido.Message("control_change", channel=ch, control=121, value=0))

    outport.send(record_disarm)

    outport.send(mido.Message("start"))
    outport.send(mmc_record_strobe)
    outport.send(record_start)

    time.sleep(1.25)

    try:
        for msg in mid.play():
            outport.send(msg)
    finally:
        time.sleep(1.25)

        for ch in range(16):
            outport.send(mido.Message("control_change", channel=ch, control=64, value=0))
            outport.send(mido.Message("control_change", channel=ch, control=123, value=0))

        outport.send(record_stop)
        outport.send(mmc_record_exit)
        outport.send(mmc_stop)
        outport.send(mido.Message("stop"))
