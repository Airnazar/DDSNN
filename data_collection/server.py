from fastapi import FastAPI
from pydantic import BaseModel

app = FastAPI()

class AccelerometerData(BaseModel):
    timestamp: float
    x: float
    y: float
    z: float

@app.post("/accelerometer/")
async def receive_accelerometer_data(data: AccelerometerData):
    # Process received accelerometer data
    timestamp = data.timestamp
    x = data.x
    y = data.y
    z = data.z

    # Save accelerometer data with timestamp to a file
    with open("abnormal_data_high.json", "a") as file:
        file.write(f"{timestamp}, {x}, {y}, {z}\n")

    return {"message": "Accelerometer data received successfully"}

