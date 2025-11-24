Pebble.addEventListener("ready", async (e) => {
  console.log("PKJS ready, sending message");

  setInterval(async () => {
    const res: APIResponse = await PebbleTS.fetchJSON("https://are-we-there-yet.hackclub.com/api/status");
    console.log("Fetched data: " + JSON.stringify(res));
    console.log("Percent completed: " + res.migration_data.percent_completed);
    // Send individual keys with full names defined in message_keys.json
    const percent = Math.round(res.migration_data.percent_completed);
    const status = res.migration_data.status;

    const message: { [key: string]: any } = {
        prct: percent,
        migration: mapState((status as any).migration || (status as any).m),
        users: mapState((status as any).users || (status as any).u),
        files: mapState((status as any).files || (status as any).f),
        dms: mapState((status as any).dms || (status as any).d)
    };

    console.log("Sending message:", JSON.stringify(message));
    PebbleTS.sendAppMessage(message).catch((err) => {
        console.error("Error sending AppMessage: " + JSON.stringify(err));
    });
  }, 10000); // Update every 10 seconds
});

function mapState(s: string) {
    switch (s) {
      case "in_background": return "BG";
      case "completed": return "C";
      case "in_progress": return "IP";
      default: return "?";
    }
}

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