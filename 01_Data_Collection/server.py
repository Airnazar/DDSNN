from fastapi import FastAPI, HTTPException
from pydantic import BaseModel
from typing import List
import os

app = FastAPI()

class AccelerometerData(BaseModel):
    timestamp: List[float]
    x: List[float]
    y: List[float]
    z: List[float]

@app.post("/accelerometer/")
async def receive_accelerometer_data(data: AccelerometerData):
    # Ensure the data length matches
    if not (len(data.timestamp) == len(data.x) == len(data.y) == len(data.z)):
        raise HTTPException(status_code=400, detail="Inconsistent data length")

    # Save accelerometer data to a file
    try:
        with open("test_5.csv", "a") as file:
            for i in range(len(data.timestamp)):
                file.write(f"{data.timestamp[i]}, {data.x[i]}, {data.y[i]}, {data.z[i]}\n")
    except Exception as e:
        raise HTTPException(status_code=500, detail=f"Failed to save data: {str(e)}")

    return {"message": "Accelerometer data received successfully"}
