// datatime.js


/**
 * @param {number | null} timestamp - The date
 * @param bool includeSeconds - whether to include seconds
 */
export function formatTimestamp(timestamp, includeSeconds=true) {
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
}        

