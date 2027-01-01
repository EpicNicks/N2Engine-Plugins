// Game Center through GameKit. Everything here runs on the main thread: GameKit may answer on another one, so its answers are
// brought back first.
#include "center.hpp"

#import <GameKit/GameKit.h>
#import <UIKit/UIKit.h>

namespace
{
    bool g_started = false;
    bool g_ready = false;                                // signed in, and what the player has is known
    UIViewController *g_form = nil;                      // Apple's sign-in form, until it has been shown
    NSMutableSet<NSString *> *g_earned = nil;            // what Game Center has, and what is on its way there
    NSMutableArray<GKAchievement *> *g_waiting = nil;    // to be sent together at the end of this frame

    void OnMain(dispatch_block_t work)
    {
        dispatch_async(dispatch_get_main_queue(), work);
    }

    void Problem(const char *what, NSError *error)
    {
        NSString *line = [NSString stringWithFormat:@"%s: %@ %ld %@", what, error.domain, static_cast<long>(error.code), error.localizedDescription];
        center::Event("problem", line.UTF8String);
    }

    bool PresentForm()
    {
        UIViewController *root = (__bridge UIViewController *)center::ViewController();
        if (g_form == nil || root == nil || root.presentedViewController != nil)
        {
            return false;
        }
        UIViewController *form = g_form;
        g_form = nil;
        [root presentViewController:form animated:YES completion:nil];
        return true;
    }

    /// What the player has already, so that nothing is sent twice and no banner comes for an old one
    void LoadEarned()
    {
        [GKAchievement loadAchievementsWithCompletionHandler:^(NSArray<GKAchievement *> *achievements, NSError *error) {
            OnMain(^{
                if (!GKLocalPlayer.localPlayer.authenticated)
                {
                    return; // signed out meanwhile: the handler has said so
                }
                if (error != nil)
                {
                    Problem("load", error);
                }
                g_earned = [NSMutableSet set];
                for (GKAchievement *one in achievements)
                {
                    if (one.completed)
                    {
                        [g_earned addObject:one.identifier];
                    }
                }
                g_ready = true;
                center::Event("signed_in", "yes");
            });
        }];
    }

    /// Apple asks for one report of many rather than many reports
    void Send()
    {
        NSArray<GKAchievement *> *sent = g_waiting;
        g_waiting = nil;
        [GKAchievement reportAchievements:sent withCompletionHandler:^(NSError *error) {
            if (error == nil)
            {
                return;
            }
            OnMain(^{
                Problem("unlock", error);
                for (GKAchievement *one in sent)
                {
                    [g_earned removeObject:one.identifier];
                    center::Event("failed", one.identifier.UTF8String);
                }
            });
        }];
    }
}

namespace center
{
    bool Start()
    {
        if (g_started)
        {
            if (g_ready)
            {
                Event("signed_in", "yes"); // a script that has just begun to listen
            }
            return true;
        }
        g_started = true;
        // GameKit keeps the handler and calls it again when the player signs in or out, or is another one
        GKLocalPlayer.localPlayer.authenticateHandler = ^(UIViewController *form, NSError *error) {
            OnMain(^{
                if (g_ready)
                {
                    g_ready = false;
                    Event("signed_in", "no"); // who comes now may be another player
                }
                g_form = form;
                if (form != nil)
                {
                    PresentForm();
                }
                else if (GKLocalPlayer.localPlayer.authenticated)
                {
                    LoadEarned();
                }
                else
                {
                    if (error != nil)
                    {
                        Problem("sign in", error);
                    }
                    Event("signed_in", "no");
                }
            });
        };
        return true;
    }

    bool SignedIn() { return g_ready; }

    bool SignIn() { return PresentForm(); }

    bool Unlock(const std::string &id, bool quiet)
    {
        NSString *identifier = [NSString stringWithUTF8String:id.c_str()];
        if (!g_ready || identifier.length == 0)
        {
            return false;
        }
        if ([g_earned containsObject:identifier])
        {
            return true;
        }
        GKAchievement *one = [[GKAchievement alloc] initWithIdentifier:identifier];
        one.percentComplete = 100.0;
        one.showsCompletionBanner = !quiet;
        [g_earned addObject:identifier];
        if (g_waiting == nil)
        {
            g_waiting = [NSMutableArray array];
            OnMain(^{ Send(); });
        }
        [g_waiting addObject:one];
        return true;
    }

    bool Show()
    {
        if (!g_ready)
        {
            return false;
        }
        [GKAccessPoint.shared triggerAccessPointWithState:GKGameCenterViewControllerStateAchievements handler:^{}];
        return true;
    }
}
