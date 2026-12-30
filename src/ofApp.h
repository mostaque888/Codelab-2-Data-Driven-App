#pragma once

#include "ofMain.h"
#include "ofxJSON.h"

struct ForecastDay {
	string day;
	string condition;
	float maxTemp;
	float minTemp;
};

class ofApp : public ofBaseApp {
public:
	void setup();
	void update();
	void draw();
	void keyPressed(int key);
	void mousePressed(int x, int y, int button);

	void fetchWeather(string city);
	void drawRoundedPanel(float x, float y, float w, float h, ofColor color, float radius = 20);
	void drawSearchBar();
	void drawCurrentWeatherCard();
	void drawForecastCards();
	void drawDetailsCard();

	// fonts
	ofTrueTypeFont fontTitle;
	ofTrueTypeFont fontBig;
	ofTrueTypeFont fontMedium;
	ofTrueTypeFont fontSmall;

	// weather data
	string cityName = "London";
	string updatedTime = "";
	string conditionText = "Partly cloudy";
	float currentTemp = 12;
	float feelsLike = 11;
	float windKph = 12;
	int humidity = 78;
	float pressureMb = 1016;
	float visibilityKm = 10;

	vector<ForecastDay> forecast;

	// ui
	string searchText = "London";
	bool showError = false;
	string errorMessage = "";

	// search button area
	ofRectangle searchButton;
};
