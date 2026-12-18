// config.js

const DEV_CONFIG = {
    statusUrl: "/test_data/status.json",
    climateHistoryUrl: "/test_data/climate_history.json",
    climateConfigUrl: "/test_data/climate_config.json"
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
