// climate-graphs.js
// @ts-nocheck

import { formatTimestamp } from "./datetime.js";

function climateGraphOptions(config) {
    return {
        elements: {
            point: {
                radius: 1
            }
        },
        plugins: {      
            legend: {
                display: false
            },
            tooltip: {
                enabled: true,
                callbacks: {
                    title: (tooltipItems) => {
                        const timestamp = tooltipItems[0].parsed.x;
                        return formatTimestamp(timestamp, false);
                    }
                }
            }
        },
        scales: {
            x: {
                type: "linear",
                bounds: "data",
                beginAtZero: false,
                ticks: {
                    maxTicksLimit: 6,
                    maxRotation: 0, 
                    callback: value => formatTimestamp(value, false)
                }
            },
            y: {
                suggestedMin: config.suggestedMin,
                suggestedMax: config.suggestedMax,
                ticks: {
                    precision: 1, 
                    maxTicksLimit: 6,
                    format: {
                        minimumFractionDigits: 1,
                        maximumFractionDigits: 1
                    }
                }
            }
        }
    };
}


/**
 * @param string canvasName - The canvas element
 * @param [number] values - The array of values
 * @param {string} config - The graph configuration
 */
function createClimateGraph(canvasName, values, config) {
    return new Chart(
        document.getElementById(canvasName),
        {
            type: "line",
            // no points or legends and limit labels on x-axis
            options: climateGraphOptions(config),
            data: {
                datasets: [{
                    data: values,
                    borderColor: config.colour,
                    tension: 0
                }]
            },
        }
    );
}

function setClimateGraphXBounds(chart, values) {
    const x = chart.options.scales.x;

    if (values.length < 2) {
        delete x.min;
        delete x.max;
        return;
    }

    x.min = values[0].x;
    x.max = values[values.length - 1].x;
}

/**
 * @param string canvasName - The canvas element
 * @param [number] values - The array of values {x: timestamp, y: value}
 * @param {string} config - The graph configuration
 */
export function updateClimateGraph(canvasName, values, config) {
    let chart = Chart.getChart(canvasName); 

    if (chart) {
        chart.data.datasets[0].data = values;
    } else {
        chart = createClimateGraph(canvasName, values, config);
    }

    setClimateGraphXBounds(chart, values);
    chart.update('none');
}
