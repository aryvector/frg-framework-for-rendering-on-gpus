// A colleague's check of debug labels, for Lesson 108's crash reports: each command buffer's label commands, in the
// order the queue runs them; an end with no region open is a mistake, and what is open is where the queue is.
#pragma once

#include <string>
#include <vector>

namespace colleague
{

struct Event { bool begin; std::string name; };

class LabelCheck
{
public:
    // One command buffer's events, as it is submitted. Returns how many ends found no region open.
    int Submit(const std::vector<Event>& events)
    {
        std::vector<std::string> open;   // the regions this command buffer opened
        int wrong = 0;
        for (const Event& e : events)
        {
            if (e.begin) open.push_back(e.name);
            else if (open.empty()) ++wrong;
            else open.pop_back();
        }
        open_ = open;
        return wrong;
    }
    std::string Where() const
    {
        std::string w;
        for (const std::string& n : open_) w += (w.empty() ? "" : " > ") + n;
        return w;
    }

private:
    std::vector<std::string> open_;
};

} // namespace colleague
