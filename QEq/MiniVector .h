#include <stdexcept>
#include <algorithm>
#pragma once

namespace qeqe {

	template <typename T>
	class vec {
	public:
		using iterator = T*;
		using const_iterator = const T*;
		using reverse_iterator = std::reverse_iterator<iterator>;
		using const_reverse_iterator = std::reverse_iterator<const_iterator>;

		vec() : data(nullptr), size_(0), capacity_(0) {}

		vec(std::initializer_list<T> list);

		~vec() noexcept {
			clear();
			operator delete(data);
		}

		vec(const vec& oth);
		vec& operator=(const vec& oth);

		vec(vec&& oth) noexcept
			:capacity_(oth.capacity_), size_(oth.size_), data(oth.data) {
			oth.data = nullptr;
			oth.capacity_ = 0;
			oth.size_ = 0;
		}

		vec& operator=(vec&& oth) noexcept;
		T& operator[](size_t index) { return data[index]; }
		const T& operator[](size_t index) const { return data[index]; }

		T& at(size_t index);
		const T& at(size_t index) const;
		T& back();
		const T& back() const;
		T& front();
		const T& front() const;

		iterator begin() noexcept;
		const_iterator begin() const noexcept;
		const_iterator cbegin() const noexcept;

		iterator end() noexcept;
		const_iterator end() const noexcept;
		const_iterator cend() const noexcept;

		reverse_iterator rbegin() noexcept;
		const_reverse_iterator rbegin() const noexcept;
		const_reverse_iterator crbegin() const noexcept;

		reverse_iterator rend() noexcept;
		const_reverse_iterator rend() const noexcept;
		const_reverse_iterator crend() const noexcept;

		size_t capacity() const;
		size_t size() const;
		bool empty() const noexcept;

		void clear() noexcept;

		void reserve(size_t newCap);
		void resize(size_t newSize_);
		void shrink_to_fit() noexcept(false);

		void erase(size_t pos);
		void pop_back();

		void insert(size_t pos, T&& elem);
		void insert(size_t pos, const T& elem);
		void insert(size_t pos, T* first, T* last);
		void insert(size_t pos, const T* first, const T* last);
		void insert(size_t pos, size_t count, const T& value);

		template <typename U>
		void push_back(U&& value);
		template<typename... Args>
		T& emplace_back(Args&&... args);
		template<typename... Args>
		T& emplace(size_t pos, Args&&... args);

		friend void swap(vec& a, vec& b) noexcept { a.swap(b); }
		void swap(vec& oth) noexcept;
		void sort();
		void rsort();
	private:
		size_t capacity_;
		size_t size_;
		T* data;

		size_t grow_capacity() const;
		void reallocate(size_t newCap);
	};

	template<typename T>
	inline void vec<T>::clear() noexcept {
		std::destroy_n(data, size_);
		size_ = 0;
	}

	template<typename T>
	inline void vec<T>::swap(vec& oth) noexcept
	{
		std::swap(capacity_, oth.capacity_);
		std::swap(size_, oth.size_);
		std::swap(data, oth.data);
	}

	template<typename T>
	size_t vec<T>::grow_capacity() const { return capacity_ == 0 ? 1 : capacity_ + (capacity_ + 1) / 2; }

	template<typename T>
	vec<T>::vec(const vec& oth)
	{
		void* mem = operator new(sizeof(T) * oth.capacity_);
		T* ptr = static_cast<T*>(mem);
		for (size_t i = 0; i < oth.size_; i++)
		{
			new (ptr + i) T(oth.data[i]);
		}
		capacity_ = oth.capacity_;
		size_ = oth.size_;
		data = ptr;
	}

	template <typename T>
	vec<T>::vec(std::initializer_list<T> list) {
		size_ = list.size();
		capacity_ = size_;
		data = static_cast<T*>(operator new(sizeof(T) * capacity_));

		std::uninitialized_copy(list.begin(), list.end(), data);
	}

	template<typename T>
	vec<T>& vec<T>::operator=(const vec& oth)
	{
		if (this != &oth) {
			void* mem = operator new(sizeof(T) * oth.capacity_);
			T* ptr = static_cast<T*>(mem);

			for (size_t i = 0; i < oth.size_; i++)
				new (ptr + i) T(oth.data[i]);

			for (size_t i = 0; i < size_; i++)
				(data + i)->~T();

			operator delete(data);

			data = ptr;
			size_ = oth.size_;
			capacity_ = oth.capacity_;
		}
		return *this;
	}

	template<typename T>
	vec<T>& vec<T>::operator=(vec&& oth) noexcept
	{
		if (&oth != this) {
			this->clear();
			operator delete(data);

			data = oth.data;
			capacity_ = oth.capacity_;
			size_ = oth.size_;

			oth.data = nullptr;
			oth.capacity_ = 0;
			oth.size_ = 0;
		}
		return *this;
	}

	template<typename T>
	inline T& vec<T>::at(size_t index) {
		if (index >= size_) throw(std::out_of_range("out_of_range"));
		return data[index];
	}

	template<typename T>
	inline const T& vec<T>::at(size_t index) const {
		if (index >= size_) throw(std::out_of_range("out_of_range"));
		return data[index];
	}

	template<typename T>
	inline size_t vec<T>::capacity() const { return capacity_; }

	template<typename T>
	inline size_t vec<T>::size() const { return size_; }

	template<typename T>
	inline bool vec<T>::empty() const noexcept { return size_ == 0; }

	template<typename T>
	inline void vec<T>::reserve(size_t newCap) {
		if (newCap <= capacity_) return;
		if (newCap > capacity_) reallocate(newCap);
	}

	template<typename T>
	inline void vec<T>::resize(size_t newSize_)
	{
		if (newSize_ == size_) return;
		else if (newSize_ < size_) {
			for (size_t i = newSize_; i < size_; i++)
				(data + i)->~T();

			size_ = newSize_;
		}
		else {
			reserve(newSize_);
			if constexpr (std::is_trivially_default_constructible_v<T>) {
				// ничего не делаем
			}
			else {
				for (size_t i = size_; i < newSize_; i++)
					new (data + i) T();
				size_ = newSize_;
			}
		}
	}

	template<typename T>
	inline void vec<T>::shrink_to_fit() noexcept(false)
	{
		if (capacity_ == size_) return;

		void* mem = operator new(sizeof(T) * size_);
		T* ptr = static_cast<T*>(mem);
		std::uninitialized_move_n(data, size_, ptr);
		for (size_t i = 0; i < size_; i++)
		{
			(data + i)->~T();
		}
		operator delete(data);
		data = ptr;
		capacity_ = size_;
	}

	template<typename T>
	inline T& vec<T>::front() {
		if (empty()) throw(std::logic_error("is_empty"));
		return data[0];
	}

	template<typename T>
	inline const T& vec<T>::front() const {
		if (empty()) throw(std::logic_error("is_empty"));
		return data[0];
	}

	template<typename T>
	inline T& vec<T>::back() {
		if (empty()) throw(std::logic_error("is_empty"));
		return data[size_ - 1];
	}

	template<typename T>
	inline const T& vec<T>::back() const {
		if (empty()) throw(std::logic_error("is_empty"));
		return data[size_ - 1];
	}

	template<typename T>
	inline void vec<T>::erase(size_t pos)
	{

		if (pos >= size_) throw(std::out_of_range("out_of_range"));
		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos, data + pos + 1, (size_ - pos - 1) * sizeof(T));
		}
		else {
			std::move(data + pos + 1, data + size_, data + pos);
		}

		data[size_ - 1].~T();
		size_--;
	}

	template<typename T>
	inline void vec<T>::insert(size_t pos, T&& elem)
	{
		if (pos > size_)
			throw std::out_of_range("position out of range");

		if (capacity_ == size_) reserve(grow_capacity());

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos + 1, data + pos, (size_ - pos) * sizeof(T));
		}
		else {
			for (size_t i = size_; i-- > pos;)
				new (data + i + 1) T(std::move(data[i]));
		}

		new (data + pos) T(std::move(elem));
		size_++;
	}

	template<typename T>
	inline void vec<T>::insert(size_t pos, const T& elem)
	{
		if (pos > size_)
			throw std::out_of_range("position out of range");

		if (capacity_ == size_) reserve(grow_capacity());

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos + 1, data + pos, (size_ - pos) * sizeof(T));
		}
		else {
			for (size_t i = size_; i-- > pos;)
				new (data + i + 1) T(std::move(data[i]));
		}

		new (data + pos) T(elem);
		size_++;
	}

	template<typename T>
	inline void vec<T>::insert(size_t pos, T* first, T* last)
	{
		if (pos > size_)
			throw std::out_of_range("position out of range");

		size_t count = last - first;
		while (capacity_ < size_ + count)
			reserve(grow_capacity());

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos + count, data + pos, (size_ - pos) * sizeof(T));
		}
		else {
			for (size_t i = size_; i-- > pos;)
				new (data + i + count) T(std::move(data[i]));
		}


		for (size_t i = 0; i < count; i++)
			new(data + pos + i) T(std::move(first[i]));

		size_ += count;
	}

	template<typename T>
	inline void vec<T>::insert(size_t pos, const T* first, const T* last)
	{
		if (pos > size_)
			throw std::out_of_range("position out of range");

		size_t count = last - first;
		while (capacity_ < size_ + count)
			reserve(grow_capacity());

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos + count, data + pos, (size_ - pos) * sizeof(T));
		}
		else {
			for (size_t i = size_; i-- > pos;)
				new (data + i + count) T(std::move(data[i]));
		}


		for (size_t i = 0; i < count; i++)
			new(data + pos + i) T(first[i]);

		size_ += count;
	}

	template<typename T>
	inline void vec<T>::insert(size_t pos, size_t count, const T& value)
	{
		if (pos > size_)
			throw std::out_of_range("position out of range");

		while (capacity_ < size_ + count)
			reserve(grow_capacity());

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos + count, data + pos, (size_ - pos) * sizeof(T));
		}
		else {
			for (size_t i = size_; i-- > pos;)
				new (data + i + count) T(std::move(data[i]));
		}

		std::uninitialized_fill_n(data + pos, count, value);
		size_ += count;
	}

	template<typename T>
	inline void vec<T>::pop_back()
	{
		if (empty())
			throw std::logic_error("pop_back on empty vector");

		data[--size_].~T();
	}

	template<typename T>
	template<typename... Args>
	inline T& vec<T>::emplace(size_t pos, Args && ...args)
	{
		if (capacity_ == size_)
			reserve(grow_capacity());

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos + 1, data + pos, (size_ - pos) * sizeof(T));
		}
		else {
			for (size_t i = size_; i-- > pos;)
			{
				new (data + i + 1) T(std::move(data[i]));
				data[i].~T();
			}
		}

		new (data + pos) T(std::forward<Args>(args));
		size_++;
		return data[pos];
	}

	template<typename T>
	template<typename... Args>
	inline T& vec<T>::emplace_back(Args&&... args)
	{
		if (capacity_ == size_)
			reserve(grow_capacity());

		new (data + size_) T(std::forward<Args>(args));
		return data[size_++];
	}

	template<typename T>
	typename vec<T>::iterator vec<T>::begin() noexcept { return data; }

	template<typename T>
	typename vec<T>::const_iterator vec<T>::begin() const noexcept { return data; }

	template<typename T>
	typename vec<T>::const_iterator vec<T>::cbegin() const noexcept { return data; }

	template<typename T>
	typename vec<T>::iterator vec<T>::end() noexcept { return data + size_; }

	template<typename T>
	typename vec<T>::const_iterator vec<T>::end() const noexcept { return data + size_; }

	template<typename T>
	typename vec<T>::const_iterator vec<T>::cend() const noexcept { return data + size_; }

	template<typename T>
	typename vec<T>::reverse_iterator vec<T>::rbegin() noexcept { return reverse_iterator(end()); }

	template<typename T>
	typename vec<T>::const_reverse_iterator vec<T>::rbegin() const noexcept { return const_reverse_iterator(end()); }

	template<typename T>
	typename vec<T>::reverse_iterator vec<T>::rend() noexcept { return reverse_iterator(begin()); }

	template<typename T>
	typename vec<T>::const_reverse_iterator vec<T>::rend() const noexcept { return const_reverse_iterator(begin()); }

	template<typename T>
	typename vec<T>::const_reverse_iterator vec<T>::crbegin() const noexcept { return const_reverse_iterator(end()); }

	template<typename T>
	typename vec<T>::const_reverse_iterator vec<T>::crend() const noexcept { return const_reverse_iterator(begin()); }

	template<typename T>
	template<typename U>
	inline void vec<T>::push_back(U&& value) {
		if (size_ == capacity_)
			reserve(grow_capacity());

		new (data + size_) T(std::forward<U>(value));
		size_++;
	}

	template<typename T>
	void vec<T>::reallocate(size_t newCap)
	{
		T* newData = static_cast<T*>(operator new(sizeof(T) * newCap));
		size_t i = 0;

		try {
			for (; i < size_; i++)
				new (newData + i) T(std::move(data[i]));
		}
		catch (...) {
			// откат: разрушить уже созданные элементы
			for (size_t j = 0; j < i; j++)
				newData[j].~T();

			operator delete(newData);
			throw;
		}

		// если всё прошло успешно:
		for (size_t i2 = 0; i2 < size_; i2++)
			data[i2].~T();

		operator delete(data);
		data = newData;
		capacity_ = newCap;
	}

	template<typename T>
	inline void vec<T>::sort()
	{
		if (size_ < 2) return;
		std::sort(data, data + size_);
	}

	template<typename T>
	inline void vec<T>::rsort()
	{
		if (size_ < 2) return;
		std::sort(data, data + size_, std::greater<T>());
	}
}