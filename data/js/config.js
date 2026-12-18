// config.js

const DEV_CONFIG = {
    statusUrl: "/status.json",
    climateHistoryUrl: "/climate_history.json",
    climateConfigUrl: "/climate_config.json"
};

const PROD_CONFIG = {
    statusUrl: "/api/status",
    climateHistoryUrl: "/api/climate/history",
    climateConfigUrl: "/api/climate/config"
};

const DEV_MODE = [
    "localhost",
    "127.0.0.1",
    "[::1]"
].includes(window.location.hostname);

export const CONFIG = DEV_MODE ? DEV_CONFIG : PROD_CONFIG;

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
