#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
    struct Node {
        T data;
        Node* left;
        Node* right;
        int npl; // null path length
        
        Node(const T& value) : data(value), left(nullptr), right(nullptr), npl(0) {}
    };
    
    Compare comp;
    Node* root;
    size_t queue_size;
    
    // Helper functions
    Node* copyNode(Node* node) {
        if (!node) return nullptr;
        Node* new_node = new Node(node->data);
        new_node->npl = node->npl;
        new_node->left = copyNode(node->left);
        new_node->right = copyNode(node->right);
        return new_node;
    }
    
    void clearNode(Node* node) {
        if (!node) return;
        clearNode(node->left);
        clearNode(node->right);
        delete node;
    }
    
    Node* merge(Node* h1, Node* h2) {
        if (!h1) return h2;
        if (!h2) return h1;
        
        // Ensure h1 has larger root
        if (comp(h1->data, h2->data)) {
            Node* temp = h1;
            h1 = h2;
            h2 = temp;
        }
        
        // Recursively merge right subtree
        h1->right = merge(h1->right, h2);
        
        // Ensure leftist property
        if (!h1->left || h1->left->npl < h1->right->npl) {
            Node* temp = h1->left;
            h1->left = h1->right;
            h1->right = temp;
        }
        
        // Update npl
        h1->npl = (h1->right ? h1->right->npl + 1 : 0);
        return h1;
    }
    
public:
	/**
	 * @brief default constructor
	 */
	priority_queue() : root(nullptr), queue_size(0) {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(nullptr), queue_size(0) {
        try {
            root = copyNode(other.root);
            queue_size = other.queue_size;
        } catch (...) {
            clearNode(root);
            root = nullptr;
            queue_size = 0;
            throw;
        }
	}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() {
        clearNode(root);
	}

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
        if (this == &other) return *this;
        
        Node* new_root = nullptr;
        try {
            new_root = copyNode(other.root);
        } catch (...) {
            clearNode(new_root);
            throw;
        }
        
        clearNode(root);
        root = new_root;
        queue_size = other.queue_size;
        return *this;
	}

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
        if (empty()) {
            throw container_is_empty();
        }
        return root->data;
	}

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
        Node* new_node = nullptr;
        try {
            new_node = new Node(e);
        } catch (...) {
            throw;
        }
        
        Node* old_root = root;
        try {
            root = merge(root, new_node);
            queue_size++;
        } catch (...) {
            // Rollback
            root = old_root;
            delete new_node;
            throw runtime_error();
        }
	}

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
        if (empty()) {
            throw container_is_empty();
        }
        
        Node* old_root = root;
        Node* left = root->left;
        Node* right = root->right;
        
        try {
            root = merge(left, right);
            queue_size--;
            delete old_root;
        } catch (...) {
            // Rollback
            root = old_root;
            root->left = left;
            root->right = right;
            throw runtime_error();
        }
	}

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const {
        return queue_size;
	}

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const {
        return queue_size == 0;
	}

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
        if (this == &other) return;
        
        size_t old_this_size = queue_size;
        size_t old_other_size = other.queue_size;
        Node* old_this_root = root;
        Node* old_other_root = other.root;
        
        try {
            root = merge(root, other.root);
            queue_size += other.queue_size;
            other.root = nullptr;
            other.queue_size = 0;
        } catch (...) {
            // Rollback both
            root = old_this_root;
            other.root = old_other_root;
            queue_size = old_this_size;
            other.queue_size = old_other_size;
            throw runtime_error();
        }
	}
};

}

#endif