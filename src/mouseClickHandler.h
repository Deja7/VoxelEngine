#pragma once

class MouseClickHandler {
public:
	bool lclick;
	bool rclick;

	void clear() {
		lclick = 0;
		rclick = 0;
	}
};