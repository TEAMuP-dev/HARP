/**
 * @file Messages.h
 * @brief Shared message resources used across UI and clients.
 * @author TEAMuP
 */

#pragma once

#include <juce_core/juce_core.h>

using namespace juce;

struct SharedMessage : public ChangeBroadcaster
{
    virtual ~SharedMessage() = default;

    virtual void setMessage(const String& m)
    {
        {
            const ScopedLock lock(messageLock);
            message = m;
        }

        sendChangeMessage();
    }

    virtual void clearMessage()
    {
        {
            const ScopedLock lock(messageLock);
            message.clear();
        }

        sendChangeMessage();
    }

    String getMessage() const
    {
        const ScopedLock lock(messageLock);
        return message;
    }

protected:
    mutable CriticalSection messageLock;
    String message;
};

struct StatusMessage : SharedMessage
{
    static constexpr int maxHistoryEntries = 250;

    void setMessage(const String& m) override
    {
        {
            const ScopedLock lock(messageLock);
            message = m;

            if (m.isNotEmpty())
            {
                String timestamp = Time::getCurrentTime().formatted("%H:%M:%S");
                history.add("[" + timestamp + "] " + m);

                while (history.size() > maxHistoryEntries)
                {
                    history.remove(0);
                }

                unread.add(m);

                while (unread.size() > maxHistoryEntries)
                {
                    unread.remove(0);
                }
            }
        }

        sendChangeMessage();
    }

    void clearMessage() override
    {
        {
            const ScopedLock lock(messageLock);
            message.clear();
            history.clear();
            unread.clear();
        }

        sendChangeMessage();
    }

    String getHistoryText() const
    {
        const ScopedLock lock(messageLock);
        return history.joinIntoString("\n");
    }

    /* Returns the messages added since the last call, oldest first. Change messages are
       coalesced, so a listener cannot rely on getMessage() to see each one. */
    StringArray takeUnreadMessages()
    {
        const ScopedLock lock(messageLock);

        StringArray taken;
        taken.swapWith(unread);

        return taken;
    }

private:
    StringArray history;
    StringArray unread;
};

struct InstructionsMessage : SharedMessage
{
};
