#include "Assignment.hpp"

#include <utility>

Assignment::Assignment(std::string name, AssignmentId id)
    : id_(std::move(id)), name_(std::move(name)) {}

AssignmentId Assignment::getId() const {
    return id_;
}

const std::string& Assignment::getName() const {
    return name_;
}
