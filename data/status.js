// status.js
// @ts-nocheck

const DEV_MODE = window.location.port === '8000';
const STATUS_URL = DEV_MODE 
    ? '/status.json'
    : '/api/status';

function msToTime(duration) {
    var milliseconds = parseInt((duration%1000)/100)
        , seconds = parseInt((duration/1000)%60)
        , minutes = parseInt((duration/(1000*60))%60)
        , hours = parseInt((duration/(1000*60*60))%24);

    hours = (hours < 10) ? "0" + hours : hours;
    minutes = (minutes < 10) ? "0" + minutes : minutes;
    seconds = (seconds < 10) ? "0" + seconds : seconds;

    return hours + ":" + minutes + ":" + seconds + "." + milliseconds;
}

function formatTimestamp(timestamp) {
    if (timestamp === null) {
        return "Retrieval time unavailable";
    }
    return new Date(timestamp * 1000).toLocaleTimeString();
}        

function formatIconUrl(icon) {
    return "https://openweathermap.org/payload/api/media/file/"
            + icon + ".png";
}

function parseCity(timezone) {
    const location = timezone.split('/')
    return location[1];
}

async function setLed(on) {
    const response = await fetch("/api/led", {
        method: "POST",
        headers: {
        'Accept': 'application/json',
        'Content-Type': 'application/json'
        },
            body: JSON.stringify({ on: on })
    });

    if (!response.ok) {
        console.error("LED command failed");
    }

    await updateStatus();
}

async function updateStatus() {
    // const response = await fetch("/api/status");
    const response = await fetch(STATUS_URL);
    const data = await response.json();

    document.getElementById("board").textContent = 
        data.board.name;
    document.getElementById("uptime").textContent = 
        msToTime(data.board.uptime_ms);
    document.getElementById("status").className = 
        data.wifi.wifi_connected ? "is-connected" : "is-disconnected";
    // document.getElementById("wifi").textContent = 
    //     data.wifi.wifi_connected ? "Connected" : "Disconnected";
    document.getElementById("ssid").textContent = 
        data.wifi.ssid;
    document.getElementById("ip").textContent = 
        data.wifi.ip;
    document.getElementById("signal_strength").textContent = 
        data.wifi.rssi + " dBm";
    document.getElementById("led").checked = 
        data.board.led_on;

    // weather
    document.getElementById("city").textContent = 
        parseCity(data.weather.timezone);
    document.getElementById("temperature").textContent = 
        Number(data.weather.temperature).toFixed(1) + "\xB0C";
    document.getElementById("feels_like").textContent = 
        Number(data.weather.feels_like).toFixed(1) + "\xB0C";
    document.getElementById("description").textContent = 
        data.weather.condition;// + " (" + data.weather.description +")";
    document.getElementById("weather_icon").src = 
        formatIconUrl(data.weather.icon);

    // const retrieved = new Date(
    //     data.weather.last_retrieved * 1000
    // );                
    // const ageSeconds = Math.floor(
    //     Date.now() / 1000 - data.weather.last_retrieved
    // );
    document.getElementById("last_retrieved").textContent = 
        formatTimestamp(data.weather.last_retrieved);
}   

updateStatus();
setInterval(updateStatus, 5000);     

