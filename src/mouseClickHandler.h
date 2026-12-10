#pragma once

class MouseClickHandler {
public:
	bool lclick = false;
	bool rclick = false;

	void clear() {
		lclick = false;
		rclick = false;
	}
};
