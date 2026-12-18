// boardstatus.js
// @ts-nocheck

import { CONFIG } from "./config.js";
import { formatTimestamp } from "./datetime.js";
import { retrieveClimateHistory, retrieveClimateHistoryConfig } from "./climate.js";

// // Allows localhost testing of the javascript/css
// const DEV_MODE = window.location.port === '8000';
// const STATUS_URL = DEV_MODE 
//     ? '/status.json'
//     : '/api/status';

// const CLIMATE_URL = DEV_MODE 
//     ? '/climate_history.json'
//     : '/api/climate/history';

// const CLIMATE_CONFIG_URL = DEV_MODE 
//     ? '/climate_config.json'
//     : '/api/climate/config';

const OPENWEATHER_ICON_URL = "https://openweathermap.org/payload/api/media/file/";


/**
 * Converts a long string of bytes into a readable format e.g KB, MB, GB, TB, YB
 * https://ourcodeworld.com/articles/read/713/converting-bytes-to-human-readable-values-kb-mb-gb-tb-pb-eb-zb-yb-with-javascript
 * @param {Int} bytes The number of bytes.
 */
function readableBytes(bytes) {
    var i = Math.floor(Math.log(bytes) / Math.log(1024)),
    sizes = ['B', 'KB', 'MB', 'GB', 'TB', 'PB', 'EB', 'ZB', 'YB'];

    return (bytes / Math.pow(1024, i)).toFixed(2) * 1 + ' ' + sizes[i];
}

/**
 * Convert milliseconds to a duration object
 * @param {number} milliseconds - The number of milliseconds
 */
function convertMilliseconds(milliseconds) {
    var days, hours, minutes, seconds, total_hours, total_minutes, total_seconds;
    
    total_seconds = Math.floor(milliseconds / 1000);
    total_minutes = Math.floor(total_seconds / 60);
    total_hours = Math.floor(total_minutes / 60);
    days = Math.floor(total_hours / 24);

    seconds = total_seconds % 60;
    minutes = total_minutes % 60;
    hours   = total_hours % 24;
  
    return { d: days, h: hours, m: minutes, s: seconds };
};

/**
 * Return a string containing number of days, hours and minutes  
 * @param {number} milliseconds - The number of milliseconds
 */
function msToTime(milliseconds) {
    var duration, days, hours, minutes, seconds;
    duration = convertMilliseconds(milliseconds);
    days = duration.d;
    hours = duration.h;
    minutes = duration.m;
    seconds = duration.s;
    return days + "d " + hours + "h " + minutes + "m " + seconds + "s";
}

// /**
//  * @param {number | null} timestamp - The date
//  * @param bool includeSeconds - whether to include seconds
//  */
// export function formatTimestamp(timestamp, includeSeconds=true) {
//     if (timestamp == null || timestamp == 0) {
//         return "<retrieval time unavailable>";
//     }

//     // use browser's default locale, but force 24-hour formatting
//     const options = {
//         hour: "2-digit",
//         minute: "2-digit",
//         hourCycle: "h23"
//     };
//     if (includeSeconds) {
//         options.second = "2-digit";
//     }
//     return new Date(timestamp * 1000).toLocaleTimeString(undefined, options);
// }        

/**
 * @param {string} icon - The icon's retrieval code
 */
function formatIconUrl(icon) {
    return OPENWEATHER_ICON_URL + icon + ".png";
}

/**
 * @param {string} timezone - The timezone, eg "Europe/Amsterdam"
 */
function parseCity(timezone) {
    const location = timezone.split('/')
    return location[1];
}

/**
 * Turn the LED on or off
 * @param {boolean} on - The LED state
 */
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

/**
 * @param {string} state - The LED state
 */
function setConnectionStatus(state) {
    const icons = {
        connected: 'check_circle',
        disconnected: 'cancel',
        unknown: 'help',
    };

    const labels = {
        connected: 'Connected',
        disconnected: 'Disconnected',
        unknown: 'Unknown',
    };
    document.getElementById("connection-status")
        .dataset.state = state; 
    document.getElementById("connection-icon")
        .textContent = icons[state]; 
    document.getElementById("connection-label")
        .textContent = labels[state]; 

}

/**
 * @param {string} data - The data
 */
function updateHeader(data) {
    document.getElementById("board").textContent = 
        data.board.name;
    document.getElementById("uptime").textContent = 
        msToTime(data.board.uptime_ms);
    setConnectionStatus(
        data.wifi.wifi_connected ? 'connected' : 'disconnected');
}

/**
 * @param {string} wifi - The wifi data
 */
function updateNetwork(wifi) {
    document.getElementById("ssid").textContent = 
        wifi.ssid;
    document.getElementById("ip").textContent = 
        wifi.ip;
    document.getElementById("signal_strength").textContent = 
        wifi.rssi + " dBm";

}

/**
 * @param {string} data - The data
 */
function updateBoard(data) {
    document.getElementById("flash_bytes").textContent = 
        readableBytes(data.memory.flash_bytes);
    document.getElementById("heap_free_bytes").textContent = 
        readableBytes(data.memory.heap_free_bytes);
    document.getElementById("heap_min_free_bytes").textContent = 
        readableBytes(data.memory.heap_min_free_bytes);
    document.getElementById("heap_largest_free_block_bytes").textContent = 
        readableBytes(data.memory.heap_largest_free_block_bytes);
    document.getElementById("psram_total_bytes").textContent = 
        readableBytes(data.memory.psram_total_bytes);
    document.getElementById("psram_free_bytes").textContent = 
        readableBytes(data.memory.psram_free_bytes);
    document.getElementById("led").checked = 
        data.board.led_on;
}
    
/**
 * @param {string} weather - The weather data
 */
function updateWeather(weather) {
    if (weather == null) {
        document.getElementById("city").textContent = "Unavailable";
        return;
    }

    document.getElementById("city").textContent = 
        parseCity(weather.timezone);
    document.getElementById("temperature").textContent = 
        Number(weather.temperature).toFixed(1) + "\xB0";
    document.getElementById("feels_like").textContent = 
        Number(weather.feels_like).toFixed(1) + "\xB0";
    document.getElementById("description").textContent = 
        weather.condition;
    document.getElementById("weather_icon").src = 
        formatIconUrl(weather.icon);
    document.getElementById("last_retrieved").textContent = 
        formatTimestamp(weather.last_retrieved);
}

/**
 * @param {string} climate - The climate data
 */
function updateClimate(climate) {
    if (climate == null) {
        return;
    }

    // Show/hide the climate-dependent cards 
    document.querySelectorAll(".climate-dependent")
        .forEach(element => {
            element.hidden = !climate.available;
        });

    document.getElementById("climate_temperature").textContent = 
        Number(climate.temperature).toFixed(1) + "\xB0";
    document.getElementById("climate_humidity").textContent = 
        Number(climate.humidity).toFixed(1) + "%";
    document.getElementById("climate_last_retrieved").textContent = 
        formatTimestamp(climate.last_retrieved);
}


function historyDurationSeconds(history) {
    if (history.length < 2) {
        return 0;
    }
    return history[history.length - 1].timestamp
        -  history[0].timestamp;
}


function formatDuration(seconds) {
    const minutes = Math.floor(seconds / 60);
    if (minutes === 0) {
        return "Less than a minute";
    }

    if (minutes === 1) {
        return "Only 1 minute";
    }

    return `Only ${minutes} minutes`;
}

async function updateStatus() {
    try {
        const response = await fetch(CONFIG.statusUrl);
        // const response = await fetch(STATUS_URL);
        const data = await response.json();

        updateHeader(data);
        updateNetwork(data.wifi);
        updateBoard(data);
        updateWeather(data.weather);
        updateClimate(data.climate);
    } catch (error) {
        setConnectionStatus('unknown');
        console.error("Status retrieval failed", error);
    }
}   

async function initialisePage() {
    // Board status is independent of climate history
    await updateStatus();
    setInterval(updateStatus, 5000);     

    try {
        await retrieveClimateHistoryConfig();
        await retrieveClimateHistory();

        document.getElementById("climate-history-range")
            .addEventListener("change", retrieveClimateHistory);

        setInterval(retrieveClimateHistory, 10000);     
    } catch (error) {
        console.error("Climate initialisation failed", error);
    }
}

initialisePage();
