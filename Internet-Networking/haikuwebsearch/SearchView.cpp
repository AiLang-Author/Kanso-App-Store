/*
 *  Made for Haiku.
 *  Distributed under the terms of the MIT license.
*/       
#include "SearchView.h"
#include "SearchService.h"
#include <String.h>
#include <TextView.h>
#include <Button.h>
#include <Message.h>
#include <LayoutBuilder.h>
#include <FindDirectory.h>
#include <Path.h>
#include <Volume.h>
#include <Directory.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <iostream>
#include <cstdlib>
#include <fstream>


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "Main view"

const float kDraggerSize = 7;
static const char* const kSearXNG = "SearXNG";


SearchView_btn::SearchView_btn(BRect frame)
	:BView(frame, "WebSearch_btn", B_FOLLOW_NONE, B_WILL_DRAW)
{
	SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
}

void		
SearchView_btn::MouseDown(BPoint point)
{	
	BPoint cursor;
	uint32 buttons;
	
	GetMouse(&cursor, &buttons);
	
	if(buttons & B_PRIMARY_MOUSE_BUTTON)
	{
		BMessage req(MSG_SEARCH);
		BMessenger messenger(Parent());
		messenger.SendMessage(&req);
	}else
	{
		BMessage req(MSG_POPUPMENU);
		BMessenger messenger(Parent());
		req.AddPoint("point", point);
		messenger.SendMessage(&req);
	}
}

SearchView_sub::SearchView_sub(BRect frame)
	:BView(frame, "WebSearch", B_FOLLOW_NONE, B_WILL_DRAW)
{
	// Initialize fTextControl
	fTextControl = new BTextControl(frame, "search", NULL, "", 
					new BMessage(MSG_SEARCH), B_FOLLOW_NONE);
					
	fTextControl->MoveTo(0, (Bounds().Height() - fTextControl->Bounds().Height())/2);
	fTextControl->SetAlignment(B_ALIGN_LEFT, B_ALIGN_LEFT);
	
	// Initialize Button
	fBtnSearch = new SearchView_btn(BRect(BPoint(0,0), BSize(50,30)));

	fTextControl->ResizeBy(-10 - fBtnSearch->Bounds().Width(), 0);
	fBtnSearch->MoveTo(frame.right - fBtnSearch->Bounds().Width() - 5, 
					(Bounds().Height() - fBtnSearch->Bounds().Height())/2);
					
	BTextView *fText = new BTextView(fBtnSearch->Bounds(), "bgView", fBtnSearch->Bounds(), B_FOLLOW_ALL, B_WILL_DRAW);
	BString text;
	text << "Search";
	fText->SetText(text);
	fText->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	fText->MoveTo(frame.right - fBtnSearch->Bounds().right - 5, 
				(Bounds().Height() - fText->Bounds().Height())/2 + 5);
	
	fText->SetAlignment(B_ALIGN_CENTER);
	fText->MakeSelectable(false);
	
	AddChild(fTextControl);
	AddChild(fBtnSearch);
	AddChild(fText);
	SetViewColor(B_TRANSPARENT_COLOR);
}

void
SearchView::iLoad()
{
	// Load Configure
	BPath path;
	std::ifstream engines;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) == B_OK
		&& path.Append(HAIKU_WEBSEARCH_DIRECTORY "/" HAIKU_WEBSEARCH_ENGINES) == B_OK)
		engines.open(path.Path());
	std::string title;
	std::string link;
	while(engines >> title >> link)
	{
		for(size_t i = 0; i < title.size(); i++)
			if(title[i] == '_')
				title[i] = ' ';
		search_engines.insert(std::pair<std::string, std::string>(title, link));
	}
	// The address is looked up when a search is made.
	search_engines[kSearXNG] = "";
	iChangeEngine(kSearXNG);
	
	fPopupMenu = new BPopUpMenu("sel_menu");
	for(std::map<std::string, std::string>::iterator it = search_engines.begin(); it!=search_engines.end(); ++it)
		fPopupMenu->AddItem(new BMenuItem(it->first.c_str(), NULL));
}


SearchView::SearchView(BRect frame) 
	:
	BView(frame, "WebSearch", B_FOLLOW_NONE, B_WILL_DRAW),
	subView(NULL)
{
	subView = new SearchView_sub(frame);
	iLoad();
	frame.left = frame.right - kDraggerSize;
	frame.top = frame.bottom - kDraggerSize;
	BDragger *dragger = new BDragger(frame, this, B_FOLLOW_RIGHT | B_FOLLOW_BOTTOM);
	AddChild(dragger);
	AddChild(subView);
}


SearchView::SearchView(BMessage *archive) 
	:
	BView(archive)
{
	subView = new SearchView_sub(archive->FindRect("bounds"));
	iLoad();
	AddChild(subView);
	SetViewColor(B_TRANSPARENT_COLOR);
}


SearchView::~SearchView()
{}


void
SearchView::AttachedToWindow()
{
	BView::AttachedToWindow();
	// Enter searches. The window may be another program's.
	subView->fTextControl->SetTarget(this);
}


void
SearchView::Draw(BRect)
{
	SetDrawingMode(B_OP_ALPHA);
}


void
SearchView::MessageReceived(BMessage *msg)
{
	//std::cout << msg->what << " (" << MSG_SEARCH << ") " << std::endl;
	switch (msg->what) {
	    case B_ABOUT_REQUESTED:
	      	iAboutRequested();
    		break; 
    	case MSG_SEARCH:
    		iSearch();
    		break;
    	case MSG_POPUPMENU:
    	{
    		BMenuItem *sel;
    		if((sel = fPopupMenu->Go(ConvertToScreen(msg->FindPoint("point")))) != NULL)
    		{
    			iChangeEngine(std::string(sel->Label()));
    		}
    	}
    		break;
		default:
			BView::MessageReceived(msg);
			break;
	}
}


BArchivable *SearchView::Instantiate(BMessage *data)
{
	return new SearchView(data);
}


status_t
SearchView::Archive(BMessage *archive, bool deep) const
{
	BView::Archive(archive, deep);

	archive->AddString("add_on", "application/x-vnd.Haiku-WebSearch");
	
	archive->AddRect("bounds", Bounds());
	
	return B_OK;
}

void
SearchView::iAboutRequested()
{
	BAlert *alert = new BAlert("about",
	"Web Search\n",
		"OK");	
	BTextView *view = alert->TextView();
	BFont font;
	view->SetStylable(true);
	view->GetFont(&font);
	font.SetSize(font.Size() + 7.0f);
	font.SetFace(B_BOLD_FACE);
	view->SetFontAndColor(0, 12, &font);
	alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);	
	alert->Go();
}

void
SearchView::iChangeEngine(std::string engine)
{
	current_engine = engine;
}

void
SearchView::iSearch()
{
	const char* query = subView->fTextControl->Text();
	std::string pattern = search_engines[current_engine];
	const char* problem = NULL;
	if (query == NULL || query[0] == '\0')
		return;
	if (current_engine == kSearXNG)
		pattern = find_searxng();
	if (pattern.empty())
		problem = "The search service (SearXNG) is not running on this PC.";
	else if (be_roster->OpenURL(search_url(pattern, query).c_str()) != B_OK)
		problem = "The web browser did not open.";
	if (problem != NULL) {
		BAlert* alert = new BAlert("search", problem, "OK", NULL, NULL,
			B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->SetFlags(alert->Flags() | B_CLOSE_ON_ESCAPE);
		alert->Go(NULL);
	}
}
