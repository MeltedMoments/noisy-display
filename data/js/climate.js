// climate.js
// @ts-nocheck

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


// const TEMPERATURE_GRAPH_CONFIG = {
//     colour: "steelblue",
//     suggestedMin: 18,
//     suggestedMax: 23
// };

// const HUMIDITy_GRAPH_CONFIG = {
//     colour: "mediumvioletred",
//     suggestedMin: 52,
//     suggestedMax: 63
// };

// const OPENWEATHER_ICON_URL = "https://openweathermap.org/payload/api/media/file/";

let climateSampleInterval = null;


// /**
//  * Converts a long string of bytes into a readable format e.g KB, MB, GB, TB, YB
//  * https://ourcodeworld.com/articles/read/713/converting-bytes-to-human-readable-values-kb-mb-gb-tb-pb-eb-zb-yb-with-javascript
//  * @param {Int} bytes The number of bytes.
//  */
// function readableBytes(bytes) {
//     var i = Math.floor(Math.log(bytes) / Math.log(1024)),
//     sizes = ['B', 'KB', 'MB', 'GB', 'TB', 'PB', 'EB', 'ZB', 'YB'];

//     return (bytes / Math.pow(1024, i)).toFixed(2) * 1 + ' ' + sizes[i];
// }

// /**
//  * Convert milliseconds to a duration object
//  * @param {number} milliseconds - The number of milliseconds
//  */
// function convertMilliseconds(milliseconds) {
//     var days, hours, minutes, seconds, total_hours, total_minutes, total_seconds;
    
//     total_seconds = Math.floor(milliseconds / 1000);
//     total_minutes = Math.floor(total_seconds / 60);
//     total_hours = Math.floor(total_minutes / 60);
//     days = Math.floor(total_hours / 24);

//     seconds = total_seconds % 60;
//     minutes = total_minutes % 60;
//     hours   = total_hours % 24;
  
//     return { d: days, h: hours, m: minutes, s: seconds };
// };

// /**
//  * Return a string containing number of days, hours and minutes  
//  * @param {number} milliseconds - The number of milliseconds
//  */
// function msToTime(milliseconds) {
//     var duration, days, hours, minutes, seconds;
//     duration = convertMilliseconds(milliseconds);
//     days = duration.d;
//     hours = duration.h;
//     minutes = duration.m;
//     seconds = duration.s;
//     return days + "d " + hours + "h " + minutes + "m " + seconds + "s";
// }

// /**
//  * @param {number | null} timestamp - The date
//  * @param bool includeSeconds - whether to include seconds
//  */
// function formatTimestamp(timestamp, includeSeconds=true) {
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

// /**
//  * @param {string} icon - The icon's retrieval code
//  */
// function formatIconUrl(icon) {
//     return OPENWEATHER_ICON_URL + icon + ".png";
// }

// /**
//  * @param {string} timezone - The timezone, eg "Europe/Amsterdam"
//  */
// function parseCity(timezone) {
//     const location = timezone.split('/')
//     return location[1];
// }

// /**
//  * Turn the LED on or off
//  * @param {boolean} on - The LED state
//  */
// async function setLed(on) {
//     const response = await fetch("/api/led", {
//         method: "POST",
//         headers: {
//         'Accept': 'application/json',
//         'Content-Type': 'application/json'
//         },
//             body: JSON.stringify({ on: on })
//     });

//     if (!response.ok) {
//         console.error("LED command failed");
//     }

//     await updateStatus();
// }

// /**
//  * @param {string} state - The LED state
//  */
// function setConnectionStatus(state) {
//     const icons = {
//         connected: 'check_circle',
//         disconnected: 'cancel',
//         unknown: 'help',
//     };

//     const labels = {
//         connected: 'Connected',
//         disconnected: 'Disconnected',
//         unknown: 'Unknown',
//     };
//     document.getElementById("connection-status")
//         .dataset.state = state; 
//     document.getElementById("connection-icon")
//         .textContent = icons[state]; 
//     document.getElementById("connection-label")
//         .textContent = labels[state]; 

// }

// /**
//  * @param {string} data - The data
//  */
// function updateHeader(data) {
//     document.getElementById("board").textContent = 
//         data.board.name;
//     document.getElementById("uptime").textContent = 
//         msToTime(data.board.uptime_ms);
//     setConnectionStatus(
//         data.wifi.wifi_connected ? 'connected' : 'disconnected');
// }

// /**
//  * @param {string} wifi - The wifi data
//  */
// function updateNetwork(wifi) {
//     document.getElementById("ssid").textContent = 
//         wifi.ssid;
//     document.getElementById("ip").textContent = 
//         wifi.ip;
//     document.getElementById("signal_strength").textContent = 
//         wifi.rssi + " dBm";

// }

// /**
//  * @param {string} data - The data
//  */
// function updateBoard(data) {
//     document.getElementById("flash_bytes").textContent = 
//         readableBytes(data.memory.flash_bytes);
//     document.getElementById("heap_free_bytes").textContent = 
//         readableBytes(data.memory.heap_free_bytes);
//     document.getElementById("heap_min_free_bytes").textContent = 
//         readableBytes(data.memory.heap_min_free_bytes);
//     document.getElementById("heap_largest_free_block_bytes").textContent = 
//         readableBytes(data.memory.heap_largest_free_block_bytes);
//     document.getElementById("psram_total_bytes").textContent = 
//         readableBytes(data.memory.psram_total_bytes);
//     document.getElementById("psram_free_bytes").textContent = 
//         readableBytes(data.memory.psram_free_bytes);
//     document.getElementById("led").checked = 
//         data.board.led_on;
// }
    
// /**
//  * @param {string} weather - The weather data
//  */
// function updateWeather(weather) {
//     if (weather == null) {
//         document.getElementById("city").textContent = "Unavailable";
//         return;
//     }

//     document.getElementById("city").textContent = 
//         parseCity(weather.timezone);
//     document.getElementById("temperature").textContent = 
//         Number(weather.temperature).toFixed(1) + "\xB0";
//     document.getElementById("feels_like").textContent = 
//         Number(weather.feels_like).toFixed(1) + "\xB0";
//     document.getElementById("description").textContent = 
//         weather.condition;
//     document.getElementById("weather_icon").src = 
//         formatIconUrl(weather.icon);
//     document.getElementById("last_retrieved").textContent = 
//         formatTimestamp(weather.last_retrieved);
// }

// /**
//  * @param {string} climate - The climate data
//  */
// function updateClimate(climate) {
//     if (climate == null) {
//         return;
//     }

//     // Show/hide the climate-dependent cards 
//     document.querySelectorAll(".climate-dependent")
//         .forEach(element => {
//             element.hidden = !climate.available;
//         });

//     document.getElementById("climate_temperature").textContent = 
//         Number(climate.temperature).toFixed(1) + "\xB0";
//     document.getElementById("climate_humidity").textContent = 
//         Number(climate.humidity).toFixed(1) + "%";
//     document.getElementById("climate_last_retrieved").textContent = 
//         formatTimestamp(climate.last_retrieved);
// }


// function climateGraphOptions(config) {
//     return {
//         elements: {
//             point: {
//                 radius: 0
//             }
//         },
//         plugins: {      
//             legend: {
//                 display: false
//             }
//         },
//         scales: {
//             x: {
//                 type: "linear",
//                 bounds: "data",
//                 beginAtZero: false,
//                 ticks: {
//                     maxTicksLimit: 6,
//                     maxRotation: 0, 
//                     callback: value => formatTimestamp(value, false)
//                 }
//             },
//             y: {
//                 suggestedMin: config.suggestedMin,
//                 suggestedMax: config.suggestedMax,
//                 ticks: {
//                     precision: 1, 
//                     maxTicksLimit: 6,
//                     format: {
//                         minimumFractionDigits: 1,
//                         maximumFractionDigits: 1
//                     }
//                 }
//             }
//         }
//     };
// }


// /**
//  * @param string canvasName - The canvas element
//  * @param [number] values - The array of values
//  * @param {string} config - The graph configuration
//  */
// function createClimateGraph(canvasName, values, config) {
//     return new Chart(
//         document.getElementById(canvasName),
//         {
//             type: "line",
//             // no points or legends and limit labels on x-axis
//             options: climateGraphOptions(config),
//             data: {
//                 datasets: [{
//                     data: values,
//                     borderColor: config.colour,
//                     tension: 0
//                 }]
//             },
//         }
//     );
// }

// function setClimateGraphXBounds(chart, values) {
//     const x = chart.options.scales.x;

//     if (values.length < 2) {
//         delete x.min;
//         delete x.max;
//         return;
//     }

//     x.min = values[0].x;
//     x.max = values[values.length - 1].x;
// }

// /**
//  * @param string canvasName - The canvas element
//  * @param [number] values - The array of values {x: timestamp, y: value}
//  * @param {string} config - The graph configuration
//  */
// function updateClimateGraph(canvasName, values, config) {
//     let chart = Chart.getChart(canvasName); 

//     if (chart) {
//         chart.data.datasets[0].data = values;
//     } else {
//         chart = createClimateGraph(canvasName, values, config);
//     }

//     setClimateGraphXBounds(chart, values);
//     chart.update('none');
// }

function getClimateSampleInterval() {
    return climateSampleInterval;
}

function rangeToSamples() {
    const range = document.getElementById("climate-history-range").value;
    if (range === 'all' || range === '') {
        return null;
    }

    const interval = getClimateSampleInterval();

    if (!Number.isFinite(interval) || interval <= 0) {
        throw new Error("Climate sample interval unavailable");
    }

    return Math.ceil(Number(range) * 60 / interval);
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

function getClimateHistoryUrl() {
    const limit = rangeToSamples();
    if (limit == null) {
        return CLIMATE_URL;
    }
    return `${CLIMATE_URL}?limit=${limit}`;
}


function updateClimateHistoryInfo(climate_data) {
    const {available_samples, 
           returned_samples,
           capacity,
           sample_interval_sec}
       = climate_data.meta;
    
    document.getElementById("climate-history-summary").hidden = 
        (available_samples === 0);

    let warning = '';
    const limit = rangeToSamples();
    if (limit === null || available_samples === 0) {
        warning = 'No history samples available yet';
        return;
    } 
    
    if (limit > returned_samples) {
        const duration = historyDurationSeconds(climate_data.climate_history);
        warning = `${formatDuration(duration)} of history available so far.`;
    }

    document.getElementById("climate-history-info").textContent =
        `Showing ${returned_samples} of ` +
        `${available_samples} samples.`;
    document.getElementById("climate-history-warning").textContent =
        `${warning}`;

    // Update the meter
    let value = (returned_samples / available_samples) * 100;
    document.getElementById("climate-history-meter").value = value;
}


async function retrieveClimateHistoryConfig() {
    const response = await fetch(CLIMATE_CONFIG_URL);
    if (!response.ok) {
        throw new Error(`HTTP ${response.status}`);
    }

    const data = await response.json();

    const interval = data.sample_interval_sec;

    if (!Number.isFinite(interval) || interval <= 0) {
        throw new Error("Climate sample interval unavailable");
    }

    climateSampleInterval = interval;
}


async function retrieveClimateHistory() {
console.log("retrieveClimateHistory()");

    try {
        const response = await fetch(getClimateHistoryUrl());
        if (!response.ok) {
            throw new Error(`HTTP ${response.status}`);
        }

        const data = await response.json();

        const history = data.climate_history;
        const temperatures = history.map(sample => ({
            x: sample.timestamp,
            y: sample.temperature
        }));
        const humidities = history.map(sample => ({
            x: sample.timestamp,
            y: sample.humidity
        }));

        updateClimateHistoryInfo(data);

        updateClimateGraph(
            "climate-temperature-canvas",
            temperatures,
            TEMPERATURE_GRAPH_CONFIG
        );

        updateClimateGraph(
            "climate-humidity-canvas",
            humidities,
            HUMIDITy_GRAPH_CONFIG
        );
    } catch (error) {
        console.error("Climate history retrieval failed", error);
    }
}   

// async function updateStatus() {
//     try {
//         const response = await fetch(STATUS_URL);
//         const data = await response.json();

//         updateHeader(data);
//         updateNetwork(data.wifi);
//         updateBoard(data);
//         updateWeather(data.weather);
//         updateClimate(data.climate);
//     } catch (error) {
//         setConnectionStatus('unknown');
//         console.error("Status retrieval failed", error);
//     }
// }   

// async function initialisePage() {
//     // Board status is independent of climate history
//     await updateStatus();
//     setInterval(updateStatus, 5000);     

//     try {
//         await retrieveClimateHistoryConfig();
//         await retrieveClimateHistory();

//         document.getElementById("climate-history-range")
//             .addEventListener("change", retrieveClimateHistory);

//         setInterval(retrieveClimateHistory, 10000);     
//     } catch (error) {
//         console.error("Climate initialisation failed", error);
//     }
// }

// initialisePage();
