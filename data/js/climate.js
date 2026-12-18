// climate.js
// @ts-nocheck

import { CONFIG } from "./config.js";
import { updateClimateGraph } from "./climate-graphs.js";

const TEMPERATURE_GRAPH_CONFIG = {
    colour: "steelblue",
    suggestedMin: 18,
    suggestedMax: 23
};

const HUMIDITY_GRAPH_CONFIG = {
    colour: "mediumvioletred",
    suggestedMin: 52,
    suggestedMax: 63
};


let climateSampleInterval = null;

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
        return CONFIG.climateHistoryUrl;
    }
    return `${CONFIG.climateHistoryUrl}?limit=${limit}`;
}

// function getClimateHistoryUrl() {
//     const limit = rangeToSamples();
//     if (limit == null) {
//         return CLIMATE_URL;
//     }
//     return `${CLIMATE_URL}?limit=${limit}`;
// }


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


export async function retrieveClimateHistoryConfig() {
    const response = await fetch(CONFIG.climateConfigUrl);
    // const response = await fetch(CLIMATE_CONFIG_URL);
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


export async function retrieveClimateHistory() {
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
            HUMIDITY_GRAPH_CONFIG
        );
    } catch (error) {
        console.error("Climate history retrieval failed", error);
    }
}   
