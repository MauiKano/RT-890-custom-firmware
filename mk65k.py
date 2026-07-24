python3 -c '
import struct

# Pfade definieren (Passe den Pfad zu deiner sauberen firmware.bin ggf. an)
fw_path = "firmware.bin"

with open(fw_path, "rb") as f:
    fw_data = f.read()

# Ein leeres 64-KB-Array (65536 Bytes) mit gelöschten Flash-Zellen (0xFF) erzeugen
full_image = bytearray([0xFF] * 65536)

# Die Firmware exakt an der 16-KB-Grenze (Offset 16384) einbetten
full_image[16384:16384+len(fw_data)] = fw_data

# Die echten Vektoren direkt aus der Firmware auslesen
msp = struct.unpack("<I", fw_data[0:4])[0]
reset_vector = struct.unpack("<I", fw_data[4:8])[0]

print(f"Echter Stack-Pointer (MSP): 0x{msp:08X}")
print(f"Echter Reset-Vektor (PC):   0x{reset_vector:08X}")

# Die echten Vektoren an die absolute Startadresse (0x08000000) schreiben
full_image[0:4] = struct.pack("<I", msp)
full_image[4:8] = struct.pack("<I", reset_vector)

# Das fertige, unfehlbare Gesamt-Image abspeichern
with open("rt890_perfect_64kb.bin", "wb") as f:
    f.write(full_image)

print("SUCCESS: rt890_perfect_64kb.bin wurde erfolgreich generiert!")
'
