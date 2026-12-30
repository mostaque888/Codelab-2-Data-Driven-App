// API documentation: https://www.weatherapi.com/docs/
#include "ofApp.h"
#include <algorithm>
#include <string>

namespace {
bool editingCity = false;
const float designWidth = 1400;
const float designHeight = 820;

std::string trimText(const std::string & text) {
	const auto start = text.find_first_not_of(" \t\r\n");
	if (start == std::string::npos) return "";
	return text.substr(start, text.find_last_not_of(" \t\r\n") - start + 1);
}

std::string urlEncode(const std::string & value) {
	const char * hex = "0123456789ABCDEF";
	std::string result;
	for (unsigned char c : value) {
		if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
			result += static_cast<char>(c);
		} else {
			result += '%';
			result += hex[c >> 4];
			result += hex[c & 15];
		}
	}
	return result;
}

// Scale long text to fit the space available.

void fitText(ofTrueTypeFont & font, const std::string & text,
	float x, float y, float width, bool right = false) {
	if (!font.isLoaded()) {
		const float w = text.size() * 8.0f;
		const float scale = w > width ? width / w : 1.0f;
		ofPushMatrix();
		ofTranslate(right ? x + width - w * scale : x, y);
		ofScale(scale, scale);
		ofDrawBitmapString(text, 0, 0);
		ofPopMatrix();
		return;
	}
	float w = font.stringWidth(text);
	float scale = w > width ? width / w : 1.0f;
	ofPushMatrix();
	ofTranslate(right ? x + width - w * scale : x, y);
	ofScale(scale, scale);
	font.drawString(text, 0, 0);
	ofPopMatrix();
}

void loadFont(ofTrueTypeFont & font, int size) {
	if (!font.load("C:/Windows/Fonts/verdana.ttf",
			size, true, true)) {
		font.load("verdana.ttf", size, true, true);
	}
}

std::string tempText(float temp) {
	return ofToString(temp, 0) + "\xC2\xB0"
								 "C";
}

// Choose a simple icon using the returned condition.

void weatherIcon(float x, float y, float radius,
	const std::string & condition) {
	std::string lower = ofToLower(condition);
	bool rain = lower.find("rain") != std::string::npos || lower.find("drizzle") != std::string::npos || lower.find("shower") != std::string::npos;
	bool clear = lower.find("sunny") != std::string::npos || lower == "clear";
	bool partly = lower.find("partly") != std::string::npos;

	if (clear || partly) {
		ofSetColor(255, 210, 65);
		ofDrawCircle(x, y - (partly ? radius * 0.2f : 0), radius * 0.8f);
	}
	if (!clear) {
		ofSetColor(218, 232, 246);
		ofDrawCircle(x - radius * 0.55f, y + radius * 0.15f, radius * 0.48f);
		ofDrawCircle(x, y - radius * 0.15f, radius * 0.60f);
		ofDrawCircle(x + radius * 0.55f, y + radius * 0.15f, radius * 0.45f);
		ofDrawRectRounded(x - radius, y + radius * 0.05f,
			radius * 2, radius * 0.60f, radius * 0.3f);
		if (rain) {
			ofSetColor(110, 190, 255);
			ofSetLineWidth(2);
			for (int i = -1; i <= 1; ++i) {
				ofDrawLine(x + i * radius * 0.5f, y + radius * 0.8f,
					x + i * radius * 0.5f - 4, y + radius * 1.15f);
			}
			ofSetLineWidth(1);
		}
	}
}
}

// Set up the window, fonts and default city.

void ofApp::setup() {
	ofSetWindowTitle("Weather Dashboard");
	ofSetWindowShape(1400, 820);
	ofSetFrameRate(30);
	ofEnableAlphaBlending();

	loadFont(fontTitle, 28);
	loadFont(fontBig, 64);
	loadFont(fontMedium, 22);
	loadFont(fontSmall, 16);

	searchButton.set(1180, 45, 140, 60);
	searchText = "London";
	cityName.clear();
	updatedTime.clear();
	forecast.clear();
	fetchWeather(searchText);
}

void ofApp::update() {
}

// Draw the dashboard using separate functions.

void ofApp::draw() {
	ofBackgroundGradient(ofColor(8, 20, 60),
		ofColor(40, 25, 70),
		OF_GRADIENT_CIRCULAR);

	// Keep the layout and click positions consistent after resizing.

	ofPushMatrix();
	ofScale(ofGetWidth() / designWidth, ofGetHeight() / designHeight);

	ofSetColor(255);
	fitText(fontTitle, "Weather Dashboard", 70, 70, 540);
	ofSetColor(200, 220, 255);
	fitText(fontSmall, "Live weather information", 72, 100, 540);
	drawSearchBar();

	if (!updatedTime.empty()) {
		drawCurrentWeatherCard();
		drawForecastCards();
		drawDetailsCard();
	} else {
		drawRoundedPanel(70, 150, 1250, 590, ofColor(40, 55, 110, 170), 25);
		ofSetColor(255);
		fitText(fontTitle, "Search for a city", 110, 220, 1100);
		fitText(fontSmall, "Click the search box, type a location and press Enter.",
			110, 270, 1100);
	}

	ofSetColor(showError ? ofColor(255, 150, 150) : ofColor(190, 220, 255));
	fitText(fontSmall, showError ? errorMessage : "Data source: WeatherAPI.com",
		70, 785, 1250);
	ofPopMatrix();
}

void ofApp::drawRoundedPanel(float x, float y, float w, float h,
	ofColor color, float radius) {
	ofSetColor(color);
	ofDrawRectRounded(x, y, w, h, radius);
}

void ofApp::drawSearchBar() {
	drawRoundedPanel(650, 45, 500, 60,
		ofColor(230, 235, 245), 15);
	ofSetColor(40);
	std::string display = searchText;
	if (editingCity) display += "|";
	if (display.empty()) display = "Enter city name";
	fitText(fontMedium, display, 675, 84, 450);

	drawRoundedPanel(searchButton.x, searchButton.y,
		searchButton.width, searchButton.height,
		ofColor(55, 120, 255), 15);
	ofSetColor(255);
	fitText(fontMedium, "Search", searchButton.x + 20,
		searchButton.y + 39, searchButton.width - 40);
}

void ofApp::drawCurrentWeatherCard() {
	float x = 70, y = 150;
	drawRoundedPanel(x, y, 720, 330, ofColor(40, 55, 110, 170), 25);
	ofSetColor(255);
	fitText(fontTitle, cityName, x + 30, y + 55, 660);
	ofSetColor(210, 220, 240);
	fitText(fontSmall, "Updated: " + updatedTime, x + 30, y + 92, 660);

	weatherIcon(x + 120, y + 180, 48, conditionText);
	ofSetColor(255);
	fitText(fontBig, tempText(currentTemp), x + 225, y + 205, 465);
	fitText(fontMedium, conditionText, x + 230, y + 250, 450);

	ofSetColor(220, 230, 255);
	ofDrawLine(x + 25, y + 270, x + 695, y + 270);
	fitText(fontSmall, "Wind: " + ofToString(windKph, 0) + " km/h",
		x + 25, y + 307, 210);
	fitText(fontSmall, "Humidity: " + ofToString(humidity) + "%",
		x + 250, y + 307, 210);
	fitText(fontSmall, "Pressure: " + ofToString(pressureMb, 0) + " hPa",
		x + 475, y + 307, 220);
}

void ofApp::drawForecastCards() {
	float x = 70, y = 520;
	drawRoundedPanel(x, y, 720, 220, ofColor(45, 55, 105, 160), 25);
	ofSetColor(255);
	fitText(fontTitle, ofToString(forecast.size()) + "-Day Forecast",
		x + 25, y + 45, 670);

	if (forecast.empty()) return;
	float gap = 15;
	float cardW = (670 - gap * (forecast.size() - 1)) / forecast.size();

	// Loop through the forecast and draw one card per day.

	for (std::size_t i = 0; i < forecast.size(); ++i) {
		float cx = x + 25 + i * (cardW + gap);
		float cy = y + 65;
		drawRoundedPanel(cx, cy, cardW, 135, ofColor(70, 80, 140, 150), 18);
		std::string date = forecast[i].day;
		if (date.size() >= 10)
			date = date.substr(8, 2) + "/" + date.substr(5, 2);
		ofSetColor(255);
		fitText(fontSmall, date, cx + 12, cy + 29, cardW - 24);
		weatherIcon(cx + cardW / 2, cy + 60, 24, forecast[i].condition);
		ofSetColor(255);
		fitText(fontSmall, tempText(forecast[i].maxTemp) + " / " + tempText(forecast[i].minTemp), cx + 12, cy + 117, cardW - 24);
	}
}

void ofApp::drawDetailsCard() {
	float x = 820, y = 150;
	drawRoundedPanel(x, y, 500, 590, ofColor(50, 55, 100, 160), 25);
	ofSetColor(255);
	fitText(fontTitle, "Weather Details", x + 30, y + 55, 440);

	std::string labels[] = {
		"Feels like", "Humidity", "Wind", "Pressure", "Visibility", "Condition"
	};
	std::string values[] = {
		tempText(feelsLike), ofToString(humidity) + "%",
		ofToString(windKph, 0) + " km/h",
		ofToString(pressureMb, 0) + " hPa",
		ofToString(visibilityKm, 0) + " km", conditionText
	};

	for (int i = 0; i < 6; ++i) {
		float rowY = y + 120 + i * 75;
		ofSetColor(210, 225, 255);
		fitText(fontSmall, labels[i], x + 30, rowY, 170);
		ofSetColor(255);
		fitText(fontSmall, values[i], x + 210, rowY, 260, true);
		if (i < 5) {
			ofSetColor(255, 255, 255, 45);
			ofDrawLine(x + 30, rowY + 24, x + 470, rowY + 24);
		}
	}
}

void ofApp::fetchWeather(std::string city) {
	editingCity = false;
	showError = true;
	city = trimText(city);
	if (city.empty()) {
		errorMessage = "Please enter a city name.";
		return;
	}

	// Do not show old or sample readings as new weather.

	updatedTime.clear();
	forecast.clear();

	// Read the API key from a separate file.

	ofBuffer buffer = ofBufferFromFile("api_key.txt");
	std::string apiKey = trimText(buffer.getText());
	if (apiKey.empty() || apiKey == "PASTE_YOUR_API_KEY_HERE") {
		errorMessage = "Add your WeatherAPI key to bin/data/api_key.txt.";
		return;
	}

	std::string url = "https://api.weatherapi.com/v1/forecast.json?key=" + urlEncode(apiKey) + "&q=" + urlEncode(city) + "&days=3&aqi=no&alerts=no";

	try {
		// Request live weather and parse the JSON response.

		ofHttpResponse response = ofLoadURL(url);
		ofxJSONElement json;
		bool parsed = response.data.size() > 0 && json.parse(response.data.getText());

		// Handle API and connection errors.

		if (parsed && json.isMember("error")) {
			int code = json["error"]["code"].asInt();
			errorMessage = code == 1006
				? "Location not found. Try another city."
				: "WeatherAPI error " + ofToString(code) + ". Check your key or account.";
			return;
		}
		if (response.status != 200 || !parsed) {
			errorMessage = "Unable to load weather. HTTP status: " + ofToString(response.status);
			return;
		}

		const Json::Value & location = json["location"];
		const Json::Value & current = json["current"];
		const Json::Value & days = json["forecast"]["forecastday"];

		if (!location["name"].isString() || !location["country"].isString() || !current["last_updated"].isString() || !current["temp_c"].isNumeric() || !current["feelslike_c"].isNumeric() || !current["wind_kph"].isNumeric() || !current["humidity"].isNumeric() || !current["pressure_mb"].isNumeric() || !current["vis_km"].isNumeric() || !current["condition"]["text"].isString() || !days.isArray() || days.empty()) {
			errorMessage = "The API returned incomplete weather data.";
			return;
		}

		// Store the weather values in variables for display.

		cityName = location["name"].asString() + ", " + location["country"].asString();
		conditionText = current["condition"]["text"].asString();
		currentTemp = current["temp_c"].asFloat();
		feelsLike = current["feelslike_c"].asFloat();
		windKph = current["wind_kph"].asFloat();
		humidity = current["humidity"].asInt();
		pressureMb = current["pressure_mb"].asFloat();
		visibilityKm = current["vis_km"].asFloat();

		// Store up to three forecast days in the vector.

		for (Json::ArrayIndex i = 0; i < days.size() && i < 3; ++i) {
			const Json::Value & day = days[i]["day"];
			if (!days[i]["date"].isString() || !day["condition"]["text"].isString() || !day["maxtemp_c"].isNumeric() || !day["mintemp_c"].isNumeric()) {
				continue;
			}
			ForecastDay item;
			item.day = days[i]["date"].asString();
			item.condition = day["condition"]["text"].asString();
			item.maxTemp = day["maxtemp_c"].asFloat();
			item.minTemp = day["mintemp_c"].asFloat();
			forecast.push_back(item);
		}
		if (forecast.empty()) {
			errorMessage = "No forecast days were returned.";
			return;
		}

		updatedTime = current["last_updated"].asString();
		searchText = city;
		showError = false;
		errorMessage.clear();
	} catch (...) {
		updatedTime.clear();
		forecast.clear();
		errorMessage = "Weather request failed. Check your internet and try again.";
	}
}

// Handle keyboard input and search on Enter.

void ofApp::keyPressed(int key) {
	if (key == OF_KEY_RETURN) {
		fetchWeather(searchText);
	} else if (key == OF_KEY_BACKSPACE) {
		editingCity = true;
		if (!searchText.empty()) searchText.pop_back();
	} else if (key == OF_KEY_ESC) {
		editingCity = false;
	} else if (key >= 32 && key <= 126) {
		if (!editingCity) {
			searchText.clear();
			editingCity = true;
		}
		if (searchText.size() < 65)
			searchText += static_cast<char>(key);
	}
}

// Handle clicks on the search box and button.

void ofApp::mousePressed(int x, int y, int button) {
	if (button != OF_MOUSE_BUTTON_LEFT) return;
	float px = x * designWidth / ofGetWidth();
	float py = y * designHeight / ofGetHeight();

	if (searchButton.inside(px, py)) {
		fetchWeather(searchText);
	} else if (px >= 650 && px <= 1150 && py >= 45 && py <= 105) {
		if (!editingCity) searchText.clear();
		editingCity = true;
	} else {
		editingCity = false;
	}
}
