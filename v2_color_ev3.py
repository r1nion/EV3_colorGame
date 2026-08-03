#!/usr/bin/env python3

import glob
import sys
import time
import serial
import random
from ev3dev2.sensor import INPUT_1, INPUT_2
from ev3dev2.sensor.lego import TouchSensor, ColorSensor

BAUD_RATE = 115200
MAX_ROUNDS = 10

def find_serial_port():
    ports = sorted(glob.glob("/dev/ttyACM*"))
    if not ports:
        print("Error: /dev/ttyACM* not found.")
        sys.exit(1)
    if len(ports) > 1:
        print("Multiple ports found: {}".format(", ".join(ports)))
        print("Using the first port: {}".format(ports[0]))
    return ports[0]

SERIAL_PORT = find_serial_port()
print("Using serial port: {}".format(SERIAL_PORT))

EV3_TO_ARDUINO = {
    5: 0,  # RED
    2: 1,  # BLUE
    3: 2,  # GREEN
    4: 3,  # YELLOW
    6: 4   # WHITE
}

ts = TouchSensor(INPUT_1)
cs = ColorSensor(INPUT_2)
cs.mode = "COL-COLOR"

ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=0.1)
time.sleep(2)

def send_command(cmd):
    message = "{}\n".format(cmd).encode("utf-8")
    ser.write(message)
    print("Sent: {}".format(cmd))

def play_game():
    sequence = [random.randint(0, 4) for _ in range(MAX_ROUNDS)]
    print("Secret Sequence: {}".format(sequence))

    for current_round in range(1, MAX_ROUNDS + 1):
        print("\n=== Round {} ===".format(current_round))
        
        round_sequence = sequence[:current_round]
        seq_str = ",".join(map(str, round_sequence))
        
        ser.reset_input_buffer()
        
        send_command("P:" + seq_str)
        wait_time = current_round * 0.7 + 0.5
        time.sleep(wait_time)
        
        print("Waiting for inputs...")
        
        for i in range(current_round):
            ts.wait_for_pressed()
            color_num = cs.color
            
            input_idx = EV3_TO_ARDUINO.get(color_num, -1)
            expected_idx = round_sequence[i]
            print("Input {}/{}: Read={}, Mapped={}, Expected={}".format(
                i+1, current_round, color_num, input_idx, expected_idx))
            
            if input_idx == expected_idx:
                ts.wait_for_released()
            else:
                send_command("X")
                print(">>> GAME OVER <<<")
                time.sleep(5.0)
                return

        if current_round == MAX_ROUNDS:
            send_command("C")
            print(">>> GAME CLEAR! <<<")
            time.sleep(5.0)
        else:
            send_command("O")
            time.sleep(1.0)

try:
    print("Ready. Press to Start!")
    while True:
        if ser.in_waiting > 0:
            try:
                line = ser.readline().decode("utf-8").strip()
                if line == "NEWGAME":
                    play_game()
                    print("\nPress to Restart!")
            except Exception as e:
                pass
        
        if ts.is_pressed:
            ts.wait_for_released()
            play_game()
            print("\nPress to Restart!")
        time.sleep(0.05)
        
except KeyboardInterrupt:
    print("Stopped.")
finally:
    ser.close()
