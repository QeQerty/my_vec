#include <stdexcept>
#include <algorithm>
#include <memory>
#pragma once

namespace qeqe {

	template <typename T, typename Alloc = std::allocator<T>>
	class vec {
	public:
		using allocator_type = Alloc;
		using traits = std::allocator_traits<allocator_type>;

		using iterator = T*;
		using const_iterator = const T*;
		using reverse_iterator = std::reverse_iterator<iterator>;
		using const_reverse_iterator = std::reverse_iterator<const_iterator>;



		vec() : data(nullptr), size_(0), capacity_(0) {}

		vec(std::initializer_list<T> list);

		~vec() noexcept {
			clear();
			traits::deallocate(alloc_, data, capacity_);
		}

		vec(const vec& oth);
		vec& operator=(const vec& oth);

		vec(vec&& oth) noexcept
			:capacity_(oth.capacity_), size_(oth.size_), alloc_(oth.alloc_), data(oth.data) {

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
		void push_back(U&& elem);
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
		allocator_type alloc_;
		T* data;

		size_t grow_capacity() const;
		void reallocate(size_t newCap);
	};

	template <typename T, typename Alloc>
	inline void vec<T, Alloc>::clear() noexcept {
		for (size_t i = 0; i < size_; ++i)
			traits::destroy(alloc_, data + i);
		size_ = 0;
	}

	template <typename T, typename Alloc>
	inline void vec<T, Alloc>::swap(vec& oth) noexcept
	{
		std::swap(capacity_, oth.capacity_);
		std::swap(size_, oth.size_);
		std::swap(data, oth.data);
	}

	template <typename T, typename Alloc>
	size_t vec<T, Alloc>::grow_capacity() const { return capacity_ == 0 ? 1 : capacity_ + (capacity_ + 1) / 2; }

	template <typename T, typename Alloc>
	vec<T, Alloc>::vec(const vec& oth)
		: alloc_(traits::select_on_container_copy_construction(oth.alloc_)),
		size_(oth.size_),
		capacity_(oth.capacity_)
	{
		data = traits::allocate(alloc_, capacity_);

		size_t i = 0;
		try {
			for (; i < size_; ++i)
				traits::construct(alloc_, data + i, oth.data[i]);
		}
		catch (...) {
			for (size_t j = 0; j < i; ++j)
				traits::destroy(alloc_, data + j);

			traits::deallocate(alloc_, data, capacity_);
			throw;
		}
	}


	template <typename T, typename Alloc>
	vec<T, Alloc>::vec(std::initializer_list<T> list)
		: alloc_(), size_(list.size()), capacity_(list.size())
	{
		data = traits::allocate(alloc_, list.size());
		std::uninitialized_copy(list.begin(), list.end(), data);
	}

	template <typename T, typename Alloc>
	vec<T, Alloc>& vec<T, Alloc>::operator=(const vec& oth)
	{
		if (this == &oth)
			return *this;

		// Правильное копирование аллокатора
		if constexpr (traits::propagate_on_container_copy_assignment::value) {
			if (alloc_ != oth.alloc_) {
				// если аллокаторы разные — сначала уничтожаем старые данные
				clear();
				traits::deallocate(alloc_, data, capacity_);
				data = nullptr;
				capacity_ = 0;
			}
			alloc_ = oth.alloc_;
		}

		// Если нужно больше памяти — выделяем новую
		if (oth.size_ > capacity_) {
			T* newData = traits::allocate(alloc_, oth.capacity_);

			size_t i = 0;
			try {
				for (; i < oth.size_; ++i)
					traits::construct(alloc_, newData + i, oth.data[i]);
			}
			catch (...) {
				for (size_t j = 0; j < i; ++j)
					traits::destroy(alloc_, newData + j);
				traits::deallocate(alloc_, newData, oth.capacity_);
				throw;
			}

			// Уничтожаем старые элементы
			for (size_t i = 0; i < size_; ++i)
				traits::destroy(alloc_, data + i);

			// Освобождаем старую память
			traits::deallocate(alloc_, data, capacity_);

			data = newData;
			capacity_ = oth.capacity_;
			size_ = oth.size_;
			return *this;
		}

		// Если памяти хватает — просто копируем элементы
		size_t i = 0;

		// Перезаписываем существующие элементы
		for (; i < size_ && i < oth.size_; ++i)
			data[i] = oth.data[i];

		// Конструируем новые элементы, если их стало больше
		for (; i < oth.size_; ++i)
			traits::construct(alloc_, data + i, oth.data[i]);

		// Уничтожаем лишние элементы, если их стало меньше
		for (; i < size_; ++i)
			traits::destroy(alloc_, data + i);

		size_ = oth.size_;
		return *this;
	}


	template<typename T, typename Alloc>
	vec<T, Alloc>& vec<T, Alloc>::operator=(vec&& oth) noexcept
	{
		if (&oth == this) return *this;
		clear();
		if (data)
			traits::deallocate(alloc_, data, capacity_);

		if constexpr (traits::propagate_on_container_move_assignment::value)
			alloc_ = std::move(oth.alloc_);

		data = oth.data;
		capacity_ = oth.capacity_;
		size_ = oth.size_;

		oth.data = nullptr;
		oth.capacity_ = 0;
		oth.size_ = 0;
		return *this;
	}

	template<typename T, typename Alloc>
	inline T& vec<T, Alloc>::at(size_t index) {
		if (index >= size_) throw(std::out_of_range("out_of_range"));
		return data[index];
	}

	template<typename T, typename Alloc>
	inline const T& vec<T, Alloc>::at(size_t index) const {
		if (index >= size_) throw(std::out_of_range("out_of_range"));
		return data[index];
	}

	template<typename T, typename Alloc>
	inline size_t vec<T, Alloc>::capacity() const { return capacity_; }

	template<typename T, typename Alloc>
	inline size_t vec<T, Alloc>::size() const { return size_; }

	template<typename T, typename Alloc>
	inline bool vec<T, Alloc>::empty() const noexcept { return size_ == 0; }

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::reserve(size_t newCap) {
		if (newCap <= capacity_) return;
		reallocate(newCap);
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::resize(size_t newSize_)
	{
		if (newSize_ == size_) return;

		if (newSize_ < size_) {
			for (size_t i = newSize_; i < size_; i++)
				traits::destroy(alloc_, data + i);

			size_ = newSize_;
			return;
		}
		reserve(newSize_);
		if constexpr (!std::is_trivially_default_constructible_v<T>) {
			for (size_t i = size_; i < newSize_; i++)
				traits::construct(alloc_, data + i, T());
		}

		size_ = newSize_;
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::shrink_to_fit() noexcept(false)
	{
		if (capacity_ == size_) return;

		T* newData = traits::allocate(alloc_, size_);
		T* newEnd = nullptr;

		try {
			newEnd = std::uninitialized_move_n(data, size_, newData);
		}
		catch (...) {
			std::destroy_n(newData, newEnd - newData);
			traits::deallocate(alloc_, newData, size_);
			throw;
		}
		std::destroy_n(data, size_);
		traits::deallocate(alloc_, data, capacity_);

		data = newData;
		capacity_ = size_;
	}

	template<typename T, typename Alloc>
	inline T& vec<T, Alloc>::front() {
		if (empty()) throw(std::logic_error("is_empty"));
		return data[0];
	}

	template<typename T, typename Alloc>
	inline const T& vec<T, Alloc>::front() const {
		if (empty()) throw(std::logic_error("is_empty"));
		return data[0];
	}

	template<typename T, typename Alloc>
	inline T& vec<T, Alloc>::back() {
		if (empty()) throw(std::logic_error("is_empty"));
		return data[size_ - 1];
	}

	template<typename T, typename Alloc>
	inline const T& vec<T, Alloc>::back() const {
		if (empty()) throw(std::logic_error("is_empty"));
		return data[size_ - 1];
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::erase(size_t pos)
	{
		if (pos >= size_) throw(std::out_of_range("out_of_range"));

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos, data + pos + 1, (size_ - pos - 1) * sizeof(T));
		}
		else {
			std::move(data + pos + 1, data + size_, data + pos);
		}

		traits::destroy(alloc_, data + size_ - 1);
		size_--;
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::insert(size_t pos, T&& elem)
	{
		if (pos > size_)
			throw std::out_of_range("position out of range");

		if (capacity_ == size_) reserve(grow_capacity());

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos + 1, data + pos, (size_ - pos) * sizeof(T));
		}
		else {
			for (size_t i = size_; i-- > pos;) {
				traits::construct(alloc_, data + i + 1, std::move(data[i]));
				traits::destroy(alloc_, data + i);
			}
		}

		traits::construct(alloc_, data + pos, std::move(elem));
		size_++;
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::insert(size_t pos, const T& elem)
	{
		if (pos > size_)
			throw std::out_of_range("position out of range");

		if (capacity_ == size_) reserve(grow_capacity());

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos + 1, data + pos, (size_ - pos) * sizeof(T));
		}
		else {
			for (size_t i = size_; i-- > pos;) {
				traits::construct(alloc_, data + i + 1, std::move(data[i]));
				traits::destroy(alloc_, data + i);
			}
		}
		traits::construct(alloc_, data + pos, elem);
		size_++;
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::insert(size_t pos, T* first, T* last)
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
			for (size_t i = size_; i-- > pos;) {
				traits::construct(alloc_, data + count + i, std::move(data[i]));
				traits::destroy(alloc_, data + i);
			}
		}

		for (size_t i = 0; i < count; i++)
			traits::construct(alloc_, data + pos + i, first[i]);

		size_ += count;
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::insert(size_t pos, const T* first, const T* last)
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
			for (size_t i = size_; i-- > pos;) {
				traits::construct(alloc_, data + count + i, std::move(data[i]));
				traits::destroy(alloc_, data + i);
			}
		}

		for (size_t i = 0; i < count; i++)
			traits::construct(alloc_, data + pos + i, first[i]);

		size_ += count;
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::insert(size_t pos, size_t count, const T& value)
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
			{
				traits::construct(alloc_, data + count + i, std::move(data[i]));
				traits::destroy(alloc_, data + i);
			}
		}

		std::uninitialized_fill_n(data + pos, count, value);
		size_ += count;
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::pop_back()
	{
		if (empty())
			throw std::logic_error("pop_back on empty vector");

		traits::destroy(alloc_, data + size_ - 1);
		size_--;
	}

	template<typename T, typename Alloc>
	template<typename... Args>
	inline T& vec<T, Alloc>::emplace(size_t pos, Args && ...args)
	{
		if (capacity_ == size_)
			reserve(grow_capacity());

		if constexpr (std::is_trivially_copyable_v<T>) {
			std::memmove(data + pos + 1, data + pos, (size_ - pos) * sizeof(T));
		}
		else {
			for (size_t i = size_; i-- > pos;)
			{
				traits::construct(alloc_, data + i + 1, std::move(data[i]));
				traits::destroy(alloc_, data + i);
			}
		}

		traits::construct(alloc_, data + pos, std::forward<Args>(args)...);
		size_++;
		return data[pos];
	}

	template<typename T, typename Alloc>
	template<typename... Args>
	inline T& vec<T, Alloc>::emplace_back(Args&&... args)
	{
		if (capacity_ == size_)
			reserve(grow_capacity());

		traits::construct(alloc_, data + size_, std::forward<Args>(args)...);
		return data[size_++];
	}

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::iterator vec<T, Alloc>::begin() noexcept { return data; }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::const_iterator vec<T, Alloc>::begin() const noexcept { return data; }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::const_iterator vec<T, Alloc>::cbegin() const noexcept { return data; }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::iterator vec<T, Alloc>::end() noexcept { return data + size_; }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::const_iterator vec<T, Alloc>::end() const noexcept { return data + size_; }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::const_iterator vec<T, Alloc>::cend() const noexcept { return data + size_; }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::reverse_iterator vec<T, Alloc>::rbegin() noexcept { return reverse_iterator(end()); }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::const_reverse_iterator vec<T, Alloc>::rbegin() const noexcept { return const_reverse_iterator(end()); }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::reverse_iterator vec<T, Alloc>::rend() noexcept { return reverse_iterator(begin()); }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::const_reverse_iterator vec<T, Alloc>::rend() const noexcept { return const_reverse_iterator(begin()); }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::const_reverse_iterator vec<T, Alloc>::crbegin() const noexcept { return const_reverse_iterator(end()); }

	template<typename T, typename Alloc>
	typename vec<T, Alloc>::const_reverse_iterator vec<T, Alloc>::crend() const noexcept { return const_reverse_iterator(begin()); }

	template<typename T, typename Alloc>
	template<typename U>
	inline void vec<T, Alloc>::push_back(U&& elem) {
		if (size_ == capacity_)
			reserve(grow_capacity());

		traits::construct(alloc_, data + size_, std::forward<U>(elem));
		size_++;
	}

	template<typename T, typename Alloc>
	void vec<T, Alloc>::reallocate(size_t newCap)
	{
		T* newData = traits::allocate(alloc_, newCap);
		size_t i = 0;

		try {
			for (; i < size_; i++)
				traits::construct(alloc_, newData + i, std::move(data[i]));
		}
		catch (...) {
			for (size_t j = 0; j < i; j++)
				traits::destroy(alloc_, newData + j);

			traits::deallocate(alloc_, newData, newCap);
			throw;
		}

		// если всё прошло успешно:
		for (size_t i2 = 0; i2 < size_; i2++)
			traits::destroy(alloc_, data + i2);

		traits::deallocate(alloc_, data, capacity_);
		data = newData;
		capacity_ = newCap;
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::sort()
	{
		if (size_ < 2) return;
		std::sort(data, data + size_);
	}

	template<typename T, typename Alloc>
	inline void vec<T, Alloc>::rsort()
	{
		if (size_ < 2) return;
		std::sort(data, data + size_, std::greater<T>());
	}
}