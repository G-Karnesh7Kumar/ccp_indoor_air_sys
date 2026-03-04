import serial
import pandas as pd
import firebase_admin
from firebase_admin import credentials, db
from datetime import datetime

# ----- Firebase Setup -----
cred = credentials.Certificate("database.json")

firebase_admin.initialize_app(cred, {
    'databaseURL': 'https://indoorrisksys-default-rtdb.asia-southeast1.firebasedatabase.app'
})

ref = db.reference("indoor_risk_data")

# ----- Serial Setup -----
ser = serial.Serial('COM7.', 9600)  # Change COM port

data_list = []

print("Collecting data... Ctrl+C to stop")

try:
    while True:
        line = ser.readline().decode().strip()
        values = line.split(",")

        if len(values) == 6:
            record = {
                "timestamp_ms": int(datetime.now().timestamp() * 1000),
                "temperature": float(values[0]),
                "humidity": float(values[1]),
                "pressure": float(values[2]),
                "movement": float(values[3]),
                "risk_level": values[4],
                "confidence": int(values[5])
            }

            # Save locally
            data_list.append(record)

            # Push to Firebase immediately
            ref.push(record)

            print("Uploaded:", record)

except KeyboardInterrupt:
    df = pd.DataFrame(data_list)
    df.to_csv("indoor_risk_dataset.csv", index=False)
    print("CSV saved successfully")