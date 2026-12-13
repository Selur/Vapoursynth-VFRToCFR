#include <cmath>
#include <deque>
#include <fstream>

#include "Core.h"

#define EPSILON 0.0005

namespace vfrtocfr {

struct timestamp {
	unsigned int num;
	double start;
	double end;
};

// Maps every CFR output frame to a source frame; returns an error message, empty on success.
std::string buildFrameMap(const std::string &timecodes, int64_t fpsNum, int64_t fpsDen, bool allowDrop, std::vector<unsigned int> &frameMap) {
	if (fpsNum <= 0 || fpsDen <= 0)
		return "Both fpsnum and fpsden need to be greater than 0.";

	unsigned int count{ 0 };
	std::deque<timestamp> inTimes;
	std::ifstream file(timecodes);
	if (!file) {
		return "Failed to open the timecodes file.";
	}

	std::string line;
	std::getline(file, line);
	while (file) {
		double i = 0;
		file >> i;
		timestamp time;
		time.start = i / 1000.0;
		time.num = count;
		count++;
		inTimes.push_back(time);
	}

	//If last line is NULL, remove the last timestamp.
	if (inTimes.size() > 1 && inTimes.back().start <= 0)
		inTimes.pop_back();

	//The duration of the last frame is the average duration, which needs a second timestamp.
	if (inTimes.size() < 2) {
		return "The timecodes file needs at least two timestamps.";
	}

	for (unsigned int i = 0; i < inTimes.size(); i++) {
		if (i != inTimes.size() - 1) {
			inTimes[i].end = inTimes[i + 1].start;
		}
	}
	inTimes.back().end = inTimes.back().start + (inTimes.back().start / (inTimes.size() - 1));

	unsigned int frames = static_cast<unsigned int>(inTimes.back().start * fpsNum / fpsDen);
	double check = frames / static_cast<double>(fpsNum) * fpsDen;
	while (check < inTimes.back().end && std::abs(check - inTimes.back().end) > static_cast<double>(EPSILON)) {
		frames++;
		check = frames / static_cast<double>(fpsNum) * fpsDen;
	}
	frameMap.resize(frames);

	bool drop = false;
	std::deque<timestamp> choices;
	for (unsigned int i = 0; i < frames; i++) {
		double starttime = i * fpsDen / static_cast<double>(fpsNum);
		double endtime = (i + 1) * fpsDen / static_cast<double>(fpsNum);

		//Remove frames that are eariler than the last frame chosen.
		while (!choices.empty() && frameMap[i - 1] > choices.front().num) {
			choices.pop_front();
		}

		//Remove frames than can't be a choice for this frame.
		while (!choices.empty() && (starttime > choices.front().end || std::abs(starttime - choices.front().end) < static_cast<double>(EPSILON))) {
			choices.pop_front();
		}

		//Add possible choices.
		while (!inTimes.empty() && endtime > inTimes.front().start && std::abs(endtime - inTimes.front().start) > static_cast<double>(EPSILON)) {
			//This if statement can only be false when the framerate from the timecodes
			//file is really low (unrealistic).
			if (starttime < inTimes.front().end && std::abs(starttime - inTimes.front().end) > static_cast<double>(EPSILON)) {
				choices.push_back(inTimes.front());
			}
			inTimes.pop_front();
		}

		//Should only occur with timestamps not starting at 0.
		if (choices.size() == 0) {
			if (!inTimes.empty() && inTimes.front().num == 0) {
				frameMap[i] = 0;
			}
			else {
				return "No valid matches found. Framerate might be too high.";
			}
		}
		else {
			std::deque<timestamp> choicesTemp{ choices };

			//Choose the VFR frame(s) with the longest duration.
			if (choicesTemp.size() > 1) {
				double longest = 0;
				for (unsigned int j = 0; j < choicesTemp.size(); j++) {
					double start;
					if (starttime > choicesTemp[j].start) {
						start = starttime;
					}
					else {
						start = choicesTemp[j].start;
					}
					double end;
					if (endtime < choicesTemp[j].end) {
						end = endtime;
					}
					else {
						end = choicesTemp[j].end;
					}
					if (longest < (end - start)) {
						longest = end - start;
					}
				}
				for (unsigned int j = 0; j < choicesTemp.size(); j++) {
					double start;
					if (starttime > choicesTemp[j].start) {
						start = starttime;
					}
					else {
						start = choicesTemp[j].start;
					}
					double end;
					if (endtime < choicesTemp[j].end) {
						end = endtime;
					}
					else {
						end = choicesTemp[j].end;
					}
					if (std::abs(longest - (end - start)) > static_cast<double>(EPSILON)) {
						choicesTemp.erase(choicesTemp.begin() + j);
						j--;
					}
				}
			}

			//Choose the VFR frame(s) that is closest to the center of the CFR frame.
			if (choicesTemp.size() > 1) {
				double mid = ((endtime - starttime) / 2) + starttime;
				double shortest = endtime - starttime;
				bool found = false;
				timestamp hasMid{};
				for (unsigned int j = 0; j < choicesTemp.size(); j++) {
					if (std::abs(mid - choicesTemp[j].start) < shortest) {
						shortest = std::abs(mid - choicesTemp[j].start);
					}
					if (std::abs(mid - choicesTemp[j].end) < shortest) {
						shortest = std::abs(mid - choicesTemp[j].end);
					}
					if (mid > choicesTemp[j].start && std::abs(mid - choicesTemp[j].start) > static_cast<double>(EPSILON) && mid < choicesTemp[j].end
						&& std::abs(mid - choicesTemp[j].end) > static_cast<double>(EPSILON)) {
						hasMid = choicesTemp[j];
						found = true;
						break;
					}
				}
				if (found) {
					choicesTemp.clear();
					choicesTemp.push_back(hasMid);
				}
				else {
					for (unsigned int j = 0; j < choicesTemp.size(); j++) {
						if (std::abs(shortest - std::abs(mid - choicesTemp[j].start)) > static_cast<double>(EPSILON)
							&& std::abs(shortest - std::abs(mid - choicesTemp[j].end)) > static_cast<double>(EPSILON)) {
							choicesTemp.erase(choicesTemp.begin() + j);
							j--;
						}
					}
				}
			}

			//By now, there should be no more than two matches left.

			//Choose the frame that hasn't been used for the CFR video yet.
			if (choicesTemp.size() > 1 && i != 0) {
				if (frameMap[i - 1] == choicesTemp.front().num) {
					choicesTemp.pop_front();
				}
				else if (frameMap[i - 1] == choicesTemp.back().num) {
					choicesTemp.pop_back();
				}
			}

			//If none of them have been used, choose the first one.
			frameMap[i] = choicesTemp.front().num;

			//Check if frames were dropped.
			if (i != 0 && choicesTemp.front().num - frameMap[i - 1] > 1) {
				drop = true;
			}
		}
	}

	if (!allowDrop && drop) {
		return "Frames were dropped. Use drop = true if you want to allow frame drops.";
	}

	return std::string();
}

}
