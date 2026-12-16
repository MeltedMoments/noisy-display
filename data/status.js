// status.js
// @ts-nocheck

// Allows localhost testing of the javascript/css
const DEV_MODE = window.location.port === '8000';
const STATUS_URL = DEV_MODE 
    ? '/status.json'
    : '/api/status';

const CLIMATE_URL = DEV_MODE 
    ? '/climate_history.json'
    : '/api/climate/history';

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

/**
 * @param {number | null} timestamp - The date
 * @param bool includeSeconds - whether to include seconds
 */
function formatTimestamp(timestamp, includeSeconds=true) {
    if (timestamp == null || timestamp == 0) {
        return "<retrieval time unavailable>";
    }

    // use browser's default locale, but force 24-hour formatting
    const options = {
        hour: "2-digit",
        minute: "2-digit",
        hourCycle: "h23"
    };
    if (includeSeconds) {
        options.second = "2-digit";
    }
    return new Date(timestamp * 1000).toLocaleTimeString(undefined, options);
    //     {
    //         hour: "2-digit",
    //         minute: "2-digit",
    //         second: "2-digit",
    //         hourCycle: "h23"
    //     }
    // );
}        

/**
 * @param {string} icon - The icon's retrieval code
 */
function formatIconUrl(icon) {
    return OPENWEATHER_ICON_URL + icon + ".png";
}

/**
 * @param {string} timezone - The timezone format "Europe/Amsterdam"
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

    document.getElementById("climate-card").hidden = ! climate.available;
    document.getElementById("climate-temperature-card").hidden = ! climate.available;
    document.getElementById("climate-humidity-card").hidden = ! climate.available;
    document.getElementById("climate_temperature").textContent = 
        Number(climate.temperature).toFixed(1) + "\xB0";
    document.getElementById("climate_humidity").textContent = 
        Number(climate.humidity).toFixed(1) + "%";
    document.getElementById("climate_last_retrieved").textContent = 
        formatTimestamp(climate.last_retrieved);
}


function parseClimateTimestamps(climate_data){
    if (climate_data == null) {
        return [];
    }

    return climate_data.climate_history.map(
        sample => formatTimestamp(sample.timestamp, false)
    );
}


function updateTemperatureGraph(climate_data, timestamps) {
    if (climate_data == null) {
        return;
    }

    // map the temperatures into an array
    const temperatures = climate_data.climate_history.map(
        sample => sample.temperature
    );

    const canvasName = "climate-temperature-canvas";
    const chart = Chart.getChart(canvasName); 

    if (chart) {
        chart.data.labels = timestamps;
        chart.data.datasets[0].data = temperatures;
        chart.update('none');
        return;
    }

    new Chart(
        document.getElementById(canvasName),
        {
            type: "line",
            data: {
                labels: timestamps,
                datasets: [{
                    label: "Temperature (°C)",
                    data: temperatures,
                    borderColor: "steelblue",
                    tension: 0.1
                }]
            }
        }
    );
}

/**
 * @param string canvasName - The canvas element
 * @param [string] timestamps - The array of formatted timestamp labels
 * @param [number] values - The array of values
 * @param string label - The graph label
 * @param string colour - The graph colour
 */
function updateClimateGraph(canvasName, timestamps, values, label, colour) {
    // if (climate_data == null) {
    //     return;
    // }

    // // map the temperatures into an array
    // const temperatures = climate_data.climate_history.map(
    //     sample => sample.temperature
    // );

    // const canvasName = "climate-temperature-canvas";
    const chart = Chart.getChart(canvasName); 

    if (chart) {
        chart.data.labels = timestamps;
        chart.data.datasets[0].data = values;
        chart.update('none');
        return;
    }

    new Chart(
        document.getElementById(canvasName),
        {
            type: "line",
            data: {
                labels: timestamps,
                datasets: [{
                    label: label,
                    data: values,
                    borderColor: colour,
                    tension: 0.1
                }]
            }
        }
    );
}


function updateHumidityGraph() {
    const temperatureChart = new Chart(
        document.getElementById("climate-humidity-canvas"),
        {
            type: "line",
            data: {
                labels: ["12:00", "12:01", "12:02", "12:03"],
                datasets: [{
                    label: "Humidity (%)",
                    data: [58.5, 58.6, 57.3, 58.1],
                    borderColor: "mediumvioletred",
                    tension: 0.1
                }]
            }
        }
    );
}

// function updateClimateGraphs() {
//     updateTemperatureGraph();
//     updateHumidityGraph();
// }


async function retrieveClimateHistory() {
    try {
        const response = await fetch(CLIMATE_URL);
        if (!response.ok) {
            throw new Error(`HTTP ${response.status}`);
        }

        const data = await response.json();

        const timestamps = parseClimateTimestamps(data);
        const history = data.climate_history;
        updateClimateGraph(
            "climate-temperature-canvas",
            timestamps,
            history.map(sample => sample.temperature),
            "Temperature (°C)",
            "steelblue"
        );
        // updateTemperatureGraph(data, timestamps);
    } catch (error) {
        console.error("Climate history retrieval failed", error);
    }
}   

async function updateStatus() {
    try {
        const response = await fetch(STATUS_URL);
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

updateStatus();
setInterval(updateStatus, 5000);     

retrieveClimateHistory();
setInterval(retrieveClimateHistory, 10000);     

