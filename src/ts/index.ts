Pebble.addEventListener("ready", async (e) => {
  console.log("PKJS ready, sending message");

  const watchInfo = Pebble.getActiveWatchInfo();
  console.log("Watch info: " + JSON.stringify(watchInfo));

  const res: APIResponse = await PebbleTS.fetchJSON("https://are-we-there-yet.hackclub.com/api/status");
  console.log("Fetched data: " + JSON.stringify(res));
  console.log("Percent completed: " + res.migration_data.percent_completed);
  let obj: { [key: string]: any } = {
    prct: `${res.migration_data.percent_completed}%`
  };
    for (const [key, state] of Object.entries(res.migration_data.status)) {
    switch (state) {
        case "in_background": obj[key.charAt(0)] = "BG"; break;
        case "completed":     obj[key.charAt(0)] = "C";  break;
        case "in_progress":   obj[key.charAt(0)] = "IP"; break;
        default:              obj[key.charAt(0)] = "?";  break;
    }
    }
  console.log("Status object: " + JSON.stringify(obj));
  // Send only the title (short string) so it fits the watch inbox buffer
  PebbleTS.sendAppMessage({ text: JSON.stringify(obj)}
  ).catch((err) => {
    console.error("Error sending AppMessage: " + JSON.stringify(err));
  });
});

interface APIResponse {
    migration_data: {
        ok: boolean,
        migration_id: string,
        status: {
            migration: string,
            users: string,
            files: string,
            dms: string,
            mpdms: string,
        },
        percent_completed: number
    }
}