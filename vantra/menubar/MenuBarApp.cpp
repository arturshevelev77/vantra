#include <Application.h>
#include <Window.h>
#include <MenuBar.h>
#include <Menu.h>
#include <MenuItem.h>
#include <StringView.h>
#include <Box.h>
#include <View.h>
#include <Roster.h>
#include <Message.h>
#include <Messenger.h>
#include <Bitmap.h>
#include <TranslationUtils.h>
#include <Path.h>
#include <FindDirectory.h>
#include <Directory.h>
#include <Entry.h>

#include <stdio.h>
#include <time.h>

const char* kAppSignature = "application/x-vnd.Vantra-MenuBar";
const uint32 kMsgAboutVantra = 'mABT';
const uint32 kMsgUpdateClock = 'mCLK';

class MenuBarView : public BView {
public:
	MenuBarView(BRect rect)
		: BView(rect, "MenuBarView", B_FOLLOW_ALL_SIDES, B_WILL_DRAW)
	{
		SetViewColor(238, 238, 238);
	}

	virtual void Draw(BRect updateRect)
	{
		BRect r = Bounds();
		// Bottom border 1px black
		SetHighColor(0, 0, 0);
		StrokeLine(BPoint(r.left, r.bottom), BPoint(r.right, r.bottom));
	}
};

class ClockView : public BStringView {
public:
	ClockView(BRect rect)
		: BStringView(rect, "ClockView", "")
	{
		SetAlignment(B_ALIGN_RIGHT);
		UpdateClock();
	}

	void UpdateClock()
	{
		time_t now = time(NULL);
		struct tm* t = localtime(&now);
		char buf[32];
		snprintf(buf, sizeof(buf), "%02d:%02d", t->tm_hour, t->tm_min);
		SetText(buf);
	}
};

class MenuBarWindow : public BWindow {
public:
	MenuBarWindow()
		: BWindow(BRect(0, 0, 10000, 19), "Vantra Menu Bar", B_TITLED_WINDOW_LOOK, B_NO_WORKSPACE_WINDOW_QUIT_RULE,
		  B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE | B_NOT_CLOSABLE | B_NOT_MOVABLE | B_AVOID_FRONT)
	{
		// Set to span full screen width at top. Get screen bounds via BScreen or assume width.
		// Actually BWindow with BRect(0, 0, width, 19) works well, or use BScreen.
		BRect screenRect;
		{
			BScreen screen;
			screenRect = screen.Frame();
		}
		ResizeTo(screenRect.Width(), 19);
		MoveTo(0, 0);

		fMainView = new MenuBarView(Bounds());
		AddChild(fMainView);

		// Menu bar
		fMenuBar = new BMenuBar(BRect(0, 0, screenRect.Width(), 19), "MenuBar");
		fMenuBar->SetViewColor(238, 238, 238);

		// Logo menu item / Vantra menu
		// We want the left item with the Vantra logo instead of Apple.
		// Let's create a BMenu named with an icon or fallback text/logo.
		BMenu* vantraMenu = new BMenu("");
		
		// Try to load logo-32.png or logo.png from standard paths or vantra/brand
		BBitmap* logoBitmap = NULL;
		// Let's search for logo-32.png in standard locations or relative
		BPath path;
		if (find_directory(B_DATA_DIRECTORY, &path) == B_OK) {
			path.Append("vantra/brand/logo-32.png");
			logoBitmap = BTranslationUtils::GetBitmap(path.Path());
		}
		if (!logoBitmap) {
			logoBitmap = BTranslationUtils::GetBitmap("/boot/system/data/vantra/brand/logo-32.png");
		}
		if (!logoBitmap) {
			logoBitmap = BTranslationUtils::GetBitmap("logo-32.png");
		}

		BMenuItem* aboutItem = new BMenuItem("About Vantra\xE2\x80\xA6", new BMessage(kMsgAboutVantra));
		aboutItem->SetTarget(this);
		vantraMenu->AddItem(aboutItem);
		vantraMenu->AddSeparatorItem();

		// Add logo menu to MenuBar
		fMenuBar->AddItem(vantraMenu);

		// If we have a logoBitmap, we can set it as the icon of the first item or custom drawing,
		// or BMenu can display a small icon if supported, or we can use a custom BMenuItem subclass.
		// In Haiku, BMenuItem supports setting an icon via SetMarked or custom drawing, or we can add a BMenu.
		// Wait, let's create a custom BMenuItem or just use BMenu with icon if possible, or draw it.
		// Actually, let's make sure the menu label or custom item displays the logo correctly.
		// Since BMenu usually displays text, if text is empty, it might be small. But let's check how Haiku does app menus or custom icons.
		// Alternatively, set the label of the menu to "Vantra" or draw a small colored square/logo if bitmap is missing.
		if (logoBitmap) {
			vantraMenu->SetLabel(logoBitmap); // BMenu::SetLabel(const BBitmap*) exists in Haiku!
			delete logoBitmap;
		} else {
			vantraMenu->SetLabel("Vantra");
		}

		fMainView->AddChild(fMenuBar);

		// Clock on the right
		fClockView = new ClockView(BRect(screenRect.Width() - 70, 2, screenRect.Width() - 10, 18));
		fMainView->AddChild(fClockView);

		// Start a periodic message to update clock every 60 seconds
		fRunner = new BMessageRunner(BMessenger(this), new BMessage(kMsgUpdateClock), 60000000LL);
	}

	~MenuBarWindow()
	{
		delete fRunner;
	}

	virtual void MessageReceived(BMessage* msg)
	{
		switch (msg->what) {
			case kMsgAboutVantra:
			{
				status_t err = be_roster->Launch("application/x-vnd.Vantra-About");
				if (err != B_OK) {
					// Fallback or try path if needed, but B-roster Launch is requested
				}
				break;
			}
			case kMsgUpdateClock:
			{
				if (fClockView) {
					fClockView->UpdateClock();
				}
				break;
			}
			default:
				BWindow::MessageReceived(msg);
				break;
		}
	}

private:
	MenuBarView* fMainView;
	BMenuBar* fMenuBar;
	ClockView* fClockView;
	BMessageRunner* fRunner;
};

class MenuBarApp : public BApplication {
public:
	MenuBarApp()
		: BApplication(kAppSignature)
	{
		MenuBarWindow* window = new MenuBarWindow();
		window->Show();
	}
};

int main(int argc, char** argv)
{
	MenuBarApp app;
	app.Run();
	return 0;
}
