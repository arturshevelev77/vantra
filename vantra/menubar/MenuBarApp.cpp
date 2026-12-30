/*
 * Copyright 2026 Vantra Project. All rights reserved.
 * Distributed under the terms of the MIT license.
 *
 * Vantra menu bar: a full-width strip at the top of the screen with the
 * Vantra menu (About Vantra...) on the left and a clock on the right.
 */

#include <Application.h>
#include <Entry.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Path.h>
#include <Roster.h>
#include <Screen.h>
#include <StringView.h>
#include <Window.h>

#include <stdio.h>
#include <time.h>

static const float kBarHeight = 20;
static const char* kAboutPath = "/boot/system/non-packaged/bin/vantra-about";

enum {
	kMsgAboutVantra = 'abvn',
	kMsgTerminal = 'trmn',
	kMsgUpdateClock = 'updc'
};


class MenuBarWindow : public BWindow {
public:
	MenuBarWindow(BRect frame)
		: BWindow(frame, "Vantra Menu Bar", B_NO_BORDER_WINDOW_LOOK,
			B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_MOVABLE | B_NOT_RESIZABLE | B_NOT_CLOSABLE
				| B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_AVOID_FOCUS),
		  fClock(NULL),
		  fRunner(NULL)
	{
		BRect barRect(0, 0, frame.Width(), kBarHeight - 1);
		BMenuBar* menuBar = new BMenuBar(barRect, "MenuBar");
		menuBar->SetViewColor(238, 238, 238);

		// Left: Vantra menu. Text label for now; the logo bitmap needs a
		// custom view and is tracked in T-050.
		BMenu* vantraMenu = new BMenu("Vantra");
		vantraMenu->AddItem(new BMenuItem("About Vantra…",
			new BMessage(kMsgAboutVantra)));
		vantraMenu->AddSeparatorItem();
		menuBar->AddItem(vantraMenu);

		BMenu* programsMenu = new BMenu("Programs");
		programsMenu->AddItem(new BMenuItem("Terminal",
			new BMessage(kMsgTerminal)));
		menuBar->AddItem(programsMenu);

		AddChild(menuBar);

		// Right: clock, updated once a minute.
		BRect clockRect(frame.Width() - 80, 2, frame.Width() - 8, kBarHeight - 3);
		fClock = new BStringView(clockRect, "Clock", "");
		fClock->SetAlignment(B_ALIGN_RIGHT);
		AddChild(fClock);
		UpdateClock();

		BMessage tick(kMsgUpdateClock);
		fRunner = new BMessageRunner(BMessenger(this), &tick, 60 * 1000000LL);
	}

	virtual ~MenuBarWindow()
	{
		delete fRunner;
	}

	virtual void MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgAboutVantra:
				LaunchAbout();
				break;
			case kMsgUpdateClock:
				UpdateClock();
				break;
			case kMsgTerminal:
				LaunchSignature("application/x-vnd.Haiku-Terminal");
				break;
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	void UpdateClock()
	{
		if (fClock == NULL)
			return;
		time_t now = time(NULL);
		struct tm local;
		localtime_r(&now, &local);
		char text[16];
		strftime(text, sizeof(text), "%H:%M", &local);
		fClock->SetText(text);
	}

	void LaunchSignature(const char* signature)
	{
		be_roster->Launch(signature);
	}

	void LaunchAbout()
	{
		BEntry entry(kAboutPath);
		entry_ref ref;
		if (entry.InitCheck() == B_OK && entry.GetRef(&ref) == B_OK)
			be_roster->Launch(&ref);
	}

	BStringView* fClock;
	BMessageRunner* fRunner;
};


class MenuBarApp : public BApplication {
public:
	MenuBarApp()
		: BApplication("application/x-vnd.Vantra-MenuBar"),
		  fWindow(NULL)
	{
	}

	virtual void ReadyToRun()
	{
		BScreen screen(B_MAIN_SCREEN_ID);
		BRect frame = screen.Frame();
		BRect barFrame(frame.left, frame.top, frame.right, frame.top + kBarHeight - 1);
		fWindow = new MenuBarWindow(barFrame);
		fWindow->Show();
	}

private:
	MenuBarWindow* fWindow;
};


int
main()
{
	MenuBarApp app;
	app.Run();
	return 0;
}
