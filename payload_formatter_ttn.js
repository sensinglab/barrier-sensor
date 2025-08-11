function decodeUplink(input) {
  const port = input.fPort;
  const bytes = input.bytes;
  let sensorName = '';
  let bucketName = '';

  if (port === 1) {
    if (bytes.length < 8) return { errors: ["Payload too short for location"] };

    const latitude = bytesToFloat(bytes.slice(0, 4));
    const longitude = bytesToFloat(bytes.slice(4, 8));

    const text = String.fromCharCode.apply(null, bytes.slice(8));
    const parts = text.split(":");

    if (parts.length === 3) {
      sensorName = parts[0];
      bucketName = parts[1];
      sensorUUID = parts[2];
    }

    return {
      data: {
        type: "location",
        latitude,
        longitude,
        sensor_name: sensorName,
        bucket: bucketName,
        sensor_uuid: sensorUUID
      }
    };
  } else if (port === 2) {
    if (bytes.length < 2) return { errors: ["Payload too short for data"] };

    const count_A = bytes[0];
    const count_B = bytes[1];

    const text = String.fromCharCode.apply(null, bytes.slice(2));
    const parts = text.split(":");

    if (parts.length === 3) {
      sensorName = parts[0];
      bucketName = parts[1];
      sensorUUID = parts[2];
    }

    return {
      data: {
        type: "detections",
        count_A,
        count_B,
        sensor_name: sensorName,
        bucket: bucketName,
        sensor_uuid: sensorUUID
      }
    };
  } else {
    return { errors: ["Unknown port"] };
  }
}

function bytesToFloat(bytes) {
  const buffer = new ArrayBuffer(4);
  const view = new DataView(buffer);
  bytes.forEach((b, i) => view.setUint8(i, b));
  return view.getFloat32(0, true);
}