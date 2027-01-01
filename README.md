# Zonneplan Energy Prices

A Tessera plugin for displaying current and forecast Zonneplan electricity prices on a Guition display.

## Features

- 24- or 48-hour electricity price chart
- Home Assistant forecast integration
- Price-based bar colours
- Current electricity price
- Minimum, maximum and average prices
- Adjustable tile size
- Guition display support

## Data source

The tile uses the Home Assistant sensor:

`sensor.zonneplan_current_electricity_tariff`

It reads the `forecast` attribute, including `datetime` and `electricity_price`. Prices are converted using:

`electricity_price / 10000000`

## Set up

1. Make sure the Zonneplan integration is providing `sensor.zonneplan_current_electricity_tariff` in Home Assistant.
2. Add this repository to Tessera as a plugin repository.
3. Build or update the firmware for your display with the plugin included.
4. Add the **Energy prices** tile to your layout.
5. Select the Zonneplan electricity tariff sensor and choose a 24- or 48-hour chart period.

The forecast attribute must contain the expected `datetime` and `electricity_price` fields.

## Status

Version 0.1.0 — Beta.

Target hardware: Guition JC8012P4A1 V3.
