
# Zonneplan Energy Prices

A Tessera plugin for displaying Zonneplan electricity prices.

## Features

- 24 or 48 hour price chart
- Home Assistant forecast integration
- Price-based bar colours
- Current electricity price
- Minimum and maximum prices
- Average price
- Adjustable tile size
- Guition display support

## Data source

Default entity:

sensor.zonneplan_current_electricity_tariff

Forecast attribute:

forecast

Price conversion:

electricity_price / 10000000

## Installation

1. Add the plugin repository in Tessera.
2. Select your Guition display.
3. Add the Energy Prices tile to Layout.
4. Select the Zonneplan sensor.
5. Choose 24 or 48 hours.

## Status

Version 0.1.0 - Beta

Hardware target:
Guition JC8012P4A1 V3
