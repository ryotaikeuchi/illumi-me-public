const {onRequest} = require("firebase-functions/v2/https");
const line = require("@line/bot-sdk");
const axios = require('axios');
const https = require('https');
const tls = require('tls');
const fs = require('fs');
const path = require('path');
const admin = require('firebase-admin');

if (!admin.apps.length) {
  admin.initializeApp();
}
const db = admin.firestore();

// Beebotte (api.beebotte.com) omits intermediate Sectigo CA certs in its TLS handshake.
// Bundle the official Sectigo intermediate chain alongside Node's standard root CAs.
const beebotteHttpsAgent = new https.Agent({
  ca: [
    ...tls.rootCertificates,
    fs.readFileSync(path.join(__dirname, 'certs', 'sectigo_beebotte_chain.pem'), 'utf8'),
  ],
});

// --- Helper function for Beebotte Integration ---
const sendToBeebotte = async (dataPayload) => {
    const BEEBOTTE_TOKEN = process.env.BEEBOTTE_TOKEN;
    const BEEBOTTE_CHANNEL = process.env.BEEBOTTE_CHANNEL;
    const BEEBOTTE_RESOURCE = process.env.BEEBOTTE_RESOURCE;
  
    if (!BEEBOTTE_TOKEN || !BEEBOTTE_CHANNEL || !BEEBOTTE_RESOURCE) {
      console.error("Beebotte environment variables (BEEBOTTE_TOKEN, BEEBOTTE_CHANNEL, BEEBOTTE_RESOURCE) are not fully set. Skipping Beebotte data sending.");
      return;
    }
  
    const beebotteUrl = `https://api.beebotte.com/v1/data/publish/${BEEBOTTE_CHANNEL}/${BEEBOTTE_RESOURCE}`;
    const payload = { data: dataPayload }; // Use the passed dataPayload
    const headers = {
      "Content-Type": "application/json",
      "X-Auth-Token": BEEBOTTE_TOKEN,
    };
  
    try {
      const response = await axios.post(beebotteUrl, payload, {
        headers,
        httpsAgent: beebotteHttpsAgent,
      });
      console.log("Successfully sent data to Beebotte:", response.data);
    } catch (error) {
      console.error("Error sending data to Beebotte:", error.response ? error.response.data : error.message);
    }
  };
  // --- End of Helper function ---

  // --- LINE Bot Webhook Function ---
exports.receiveLine = onRequest(async (req, res) => {
    // Initialize config and client inside the handler to ensure environment variables are loaded
    const config = {
      channelAccessToken: process.env.LINE_CHANNEL_ACCESS_TOKEN,
      channelSecret: process.env.LINE_CHANNEL_SECRET,
    };
    const client = new line.Client(config);
  
    // Validate signature
    const signature = req.headers["x-line-signature"];
    if (
      !signature ||
      !req.rawBody ||
      !config.channelSecret ||
      !line.validateSignature(req.rawBody, config.channelSecret, signature)
    ) {
      res.status(401).send("Invalid signature");
      return;
    }
  
    const events = req.body.events;
    if (!events || events.length === 0) {
      res.status(200).send("OK");
      return;
    }
  
    try {
      await Promise.all(events.map(handleEvent(client))); // Pass client to handleEvent
      res.status(200).send("OK");
    } catch (err) {
      console.error("Error handling LINE event:", err.message || err);
      res.status(500).send("Error");
    }
  });

  // handleEvent now takes the client as an argument
const LED_PATTERNS = {
    BLINK: 'blink',
    FLOW: 'flow',
  };

const PATTERN_SPEED_MS = {
    [LED_PATTERNS.BLINK]: 500,
    [LED_PATTERNS.FLOW]: 300,
  };
  
const DEFAULT_PATTERN_COLORS = ['#FF0000', '#00FF00', '#FFFF00', '#FFA500'];
const HEX_COLOR_REGEX = /^#[0-9A-Fa-f]{6}$/;

const sanitizePattern = (mode) =>
  mode === LED_PATTERNS.BLINK || mode === LED_PATTERNS.FLOW
    ? mode
    : LED_PATTERNS.FLOW;

const sanitizeColors = (colors) => {
  if (!Array.isArray(colors) || colors.length === 0) {
    return DEFAULT_PATTERN_COLORS;
  }
  const validColors = colors
    .slice(0, 4)
    .filter((c) => typeof c === 'string' && HEX_COLOR_REGEX.test(c));
  return validColors.length > 0 ? validColors : DEFAULT_PATTERN_COLORS;
};

const maskUserId = (id) => {
  if (!id || typeof id !== 'string') return 'unknown';
  return id.length > 8 ? `${id.slice(0, 5)}...${id.slice(-4)}` : '***';
};

const handleEvent = (client) => async (event) => {
    if (typeof event !== "object" || event === null) {
      return Promise.resolve(null);
    }

    // ユーザーIDとFirestoreからの設定読み込み
    let userId = null;
    let maskedId = 'unknown';
    let userSettings = null;
    if (event.source && event.source.userId) {
        userId = event.source.userId;
        maskedId = maskUserId(userId);
        console.log(`Received event: type=${event.type}, user=${maskedId}`);
        const userDocRef = db.collection('users').doc(userId);
        const docSnap = await userDocRef.get();
        if (docSnap.exists) {
            userSettings = docSnap.data()?.settings;
            console.log(`User settings for ${maskedId}:`, userSettings);
        } else {
            console.log(`No settings found for user ${maskedId}.`);
        }
    } else {
        console.log(`Received event: type=${event.type}`);
    }
    switch (event.type) {
      case "follow":
        return client.replyMessage(event.replyToken, {
          type: "text",
          text: "友だち追加ありがとうございます！",
        });
      case "beacon":
        if (event.beacon.type === "enter") {
          const hwid = event.beacon.hwid;

          if (!userSettings || userSettings.isOn === false) {
            console.log(`User ${maskedId} has no settings or LED setting is OFF. Ignoring beacon event.`);
            return Promise.resolve(null);
          }
          
          const selectedPattern = sanitizePattern(userSettings.mode);
          const beaconCommand = {
            pattern: selectedPattern,
            colors: sanitizeColors(userSettings.colors),
            speed: PATTERN_SPEED_MS[selectedPattern] || 300,
          };
          await sendToBeebotte(beaconCommand);
  
          return client.replyMessage(event.replyToken, {
            type: "text",
            text: `ビーコンの範囲に入りました！\nHWID: ${hwid}`,
          });
        }
        break;
      case "message":
        if (event.message.type === "text") {
          if (!userSettings || userSettings.isOn === false) {
            console.log(`User ${maskedId} has no settings or LED setting is OFF. Ignoring message event.`);
            return Promise.resolve(null);
          }

          const text = event.message.text;
          let selectedPattern = null;

          if (text.includes("イルミミー点滅")) {
            selectedPattern = LED_PATTERNS.BLINK;
          } else if (text.includes("イルミミー流れ")) {
            selectedPattern = LED_PATTERNS.FLOW;
          } else {
            return Promise.resolve(null);
          }
          
          const selectedColors = sanitizeColors(userSettings.colors);
          const ledCommand = {
            pattern: selectedPattern,
            colors: selectedColors,
            speed: PATTERN_SPEED_MS[selectedPattern] || 300,
          };
  
          await sendToBeebotte(ledCommand);
  
          return client.replyMessage(event.replyToken, {
            type: "text",
            text: `LED controlled: Pattern=${ledCommand.pattern}`,
          });
        }
        break;
          default:
            return Promise.resolve(null);
        }
      };
