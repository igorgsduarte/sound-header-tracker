import fs from 'node:fs'

function saveSample(
  type: "TelemetryDescription" | "SessionInfo" | "Telemetry",
  time: Date,
  data: any
) {
  var fileName = "./sample-data/rec/" + time + "-" + type + ".json";

  fs.writeFile(fileName, JSON.stringify(data), function (err) {
    if (err) throw err;
  });
}
